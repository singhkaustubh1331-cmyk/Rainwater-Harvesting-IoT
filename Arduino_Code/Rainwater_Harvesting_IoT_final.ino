
/*
  Smart Water Monitoring System
  Board: NodeMCU ESP8266

  ADS1115:
    A0 = pH sensor analog output
    A2 = Rain sensor analog output
    SDA = D6
    SCL = D5
    ADDR = GND (I2C address 0x48)

  Direct NodeMCU connection:
    A0 = TDS sensor analog output

  JSN-SR04T:
    TRIG = D1
    ECHO = D2 (use a suitable voltage divider)

  Google Sheets:
    Distance_cm, RainValue, RainStatus, pH,
    pH_Voltage, TDS_ppm, TDS_Voltage
*/

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <Adafruit_ADS1X15.h>
#include <math.h>

// ------------ WIFI AND GOOGLE SHEETS ------------

const char* ssid = "GalaxyS21";
const char* password = "00000000";

const char* serverName =
"https://script.google.com/macros/s/AKfycbzy5DqnBP0FGk1eu2HhHgyJY1e3PD3l2QvsVdAC7Q7_I_tTmMHTmauD4H__ebnnIVIf/exec";

const unsigned long SEND_INTERVAL_MS = 10000;

// ------------ PIN CONFIGURATION ------------

#define TRIG_PIN D1
#define ECHO_PIN D2

#define SDA_PIN D6
#define SCL_PIN D5

#define CH_PH   0
#define CH_RAIN 2

// ------------ SENSOR SETTINGS ------------

// Replace these with actual readings from pH 4, 7 and 9
// calibration buffer solutions.
float V_PH4 = 1.50;
float V_PH7 = 2.00;
float V_PH9 = 2.50;

const float PH_V_MIN_VALID = 0.30;
const float PH_V_MAX_VALID = 3.20;

// TDS sensor settings
float waterTempC = 25.0;
float TDS_CAL = 1.0;

// IMPORTANT:
// This assumes your NodeMCU board's A0 input range is 0-3.3 V.
// Verify the board's actual A0 range before using this value.
const float TDS_A0_MAX_VOLTAGE = 3.30;

// Rain module powered by 3.3 V
const float RAIN_VREF = 3.30;

// ------------ GLOBAL OBJECTS ------------

Adafruit_ADS1115 ads;
WiFiClientSecure client;

bool adsOK = false;
unsigned long lastSend = 0;

// ------------ READ ADS1115 VOLTAGE ------------

float readADSVolts(uint8_t channel, int samples = 15) {
  if (!adsOK) return NAN;

  float sum = 0.0;

  for (int i = 0; i < samples; i++) {
    int16_t raw = ads.readADC_SingleEnded(channel);
    sum += ads.computeVolts(raw);
    delay(5);
  }

  return sum / samples;
}

// ------------ READ NODEMCU A0 VOLTAGE ------------

float readTDSVoltage(int samples = 20) {
  unsigned long sum = 0;

  for (int i = 0; i < samples; i++) {
    sum += analogRead(A0);
    delay(5);
  }

  float averageRaw = (float)sum / samples;

  return averageRaw * TDS_A0_MAX_VOLTAGE / 1023.0;
}

// ------------ ULTRASONIC DISTANCE ------------

float readDistanceOnce() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
      pulseIn(ECHO_PIN, HIGH, 40000UL);

  if (duration == 0) return -1.0;

  return duration * 0.0343 / 2.0;
}

float readDistance() {
  float readings[5];
  int count = 0;

  for (int i = 0; i < 5; i++) {
    float d = readDistanceOnce();

    if (d > 0) {
      readings[count++] = d;
    }

    delay(60);
  }

  if (count == 0) return -1.0;

  // Sort valid readings
  for (int i = 1; i < count; i++) {
    float key = readings[i];
    int j = i - 1;

    while (j >= 0 && readings[j] > key) {
      readings[j + 1] = readings[j];
      j--;
    }

    readings[j + 1] = key;
  }

  return readings[count / 2];
}

// ------------ pH CONVERSION ------------

float voltageToPH(float v) {
  float ph;

  if (v <= V_PH7) {
    if (V_PH7 == V_PH4) return NAN;

    ph = 7.0 + (v - V_PH7) *
         (7.0 - 4.0) / (V_PH7 - V_PH4);
  } else {
    if (V_PH9 == V_PH7) return NAN;

    ph = 7.0 + (v - V_PH7) *
         (9.0 - 7.0) / (V_PH9 - V_PH7);
  }

  return constrain(ph, 0.0, 14.0);
}

// ------------ TDS CONVERSION ------------

float voltageToTDS(float v) {
  float compensation =
      1.0 + 0.02 * (waterTempC - 25.0);

  float compensatedVoltage = v / compensation;

  float tds =
      (133.42 * compensatedVoltage *
                    compensatedVoltage *
                    compensatedVoltage
       - 255.86 * compensatedVoltage *
                    compensatedVoltage
       + 857.39 * compensatedVoltage) * 0.5;

  tds *= TDS_CAL;

  if (tds < 0) tds = 0;

  return tds;
}

// ------------ URL ENCODING ------------

String urlEncode(const String& s) {
  String out;
  const char* hex = "0123456789ABCDEF";

  for (size_t i = 0; i < s.length(); i++) {
    unsigned char c = (unsigned char)s[i];

    if (isalnum(c) || c == '-' || c == '_' ||
        c == '.' || c == '~') {
      out += (char)c;
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0F];
    }
  }

  return out;
}

// ------------ WIFI CONNECTION ------------

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Connecting to WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi connection failed.");
  }
}

// ------------ ADS1115 INITIALIZATION ------------

void initADS() {
  Wire.begin(SDA_PIN, SCL_PIN);

  adsOK = ads.begin(0x48, &Wire);

  if (adsOK) {
    ads.setGain(GAIN_ONE);

    Serial.println("ADS1115 detected.");
  } else {
    Serial.println(
      "ADS1115 NOT detected. Check VDD, GND, SDA, SCL and ADDR."
    );
  }
}

// ------------ SETUP ------------

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("Water Monitoring System Starting...");

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  initADS();
  connectWiFi();

  // Testing convenience. For production, validate TLS certificates.
  client.setInsecure();

  Serial.println("Setup complete.");
}

// ------------ MAIN LOOP ------------

void loop() {
  if (millis() - lastSend < SEND_INTERVAL_MS &&
      lastSend != 0) {
    return;
  }

  lastSend = millis();

  if (!adsOK) {
    initADS();
  }

  // 1. Ultrasonic distance
  float distance = readDistance();

  // 2. Rain sensor: ADS1115 A1
  float rainVoltage = readADSVolts(CH_RAIN);

  int rainValue = -1;

  if (!isnan(rainVoltage)) {
    rainValue = (int)constrain(
      rainVoltage / RAIN_VREF * 1023.0,
      0.0, 1023.0
    );
  }

  String rainStatus;

  if (rainValue < 0) {
    rainStatus = "SENSOR ERROR";
  } else if (rainValue > 800) {
    rainStatus = "NO RAIN";
  } else if (rainValue > 400) {
    rainStatus = "LIGHT/MODERATE RAIN";
  } else {
    rainStatus = "HEAVY RAIN";
  }

  // 3. pH sensor: ADS1115 A0
  float phVoltage = readADSVolts(CH_PH);

  bool phValid =
      !isnan(phVoltage) &&
      phVoltage >= PH_V_MIN_VALID &&
      phVoltage <= PH_V_MAX_VALID;

  float ph = phValid ? voltageToPH(phVoltage) : NAN;

  // 4. TDS sensor: NodeMCU's A0 directly
  float tdsVoltage = readTDSVoltage();
  float tds = voltageToTDS(tdsVoltage);

  // ------------ SERIAL MONITOR ------------

  Serial.println("\n========== WATER MONITOR ==========");

  Serial.print("Distance_cm: ");
  if (distance < 0) Serial.println("ERROR");
  else Serial.println(distance, 1);

  Serial.print("RainValue: ");
  Serial.println(rainValue);

  Serial.print("RainStatus: ");
  Serial.println(rainStatus);

  Serial.print("pH: ");
  if (phValid) Serial.println(ph, 2);
  else Serial.println("CHECK SENSOR/CALIBRATION");

  Serial.print("pH_Voltage: ");
  if (!isnan(phVoltage)) Serial.println(phVoltage, 3);
  else Serial.println("ERROR");

  Serial.print("TDS_ppm: ");
  Serial.println(tds, 0);

  Serial.print("TDS_Voltage: ");
  Serial.println(tdsVoltage, 3);

  // ------------ WIFI CHECK ------------

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected. Reconnecting...");
    connectWiFi();

    if (WiFi.status() != WL_CONNECTED) return;
  }

  // ------------ SEND TO GOOGLE SHEETS ------------

  String url = String(serverName);

  url += "?distance=";
  url += (distance < 0) ? "" : String(distance, 1);

  url += "&rainValue=";
  url += String(rainValue);

  url += "&rainStatus=";
  url += urlEncode(rainStatus);

  url += "&ph=";
  url += phValid ? String(ph, 2) : String("FAULT");

  url += "&phV=";
  url += isnan(phVoltage) ? "" : String(phVoltage, 3);

  url += "&tds=";
  url += String(tds, 0);

  url += "&tdsV=";
  url += String(tdsVoltage, 3);

  HTTPClient http;
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setTimeout(15000);

  if (http.begin(client, url)) {
    int httpCode = http.GET();

    Serial.print("Google Sheets HTTP code: ");
    Serial.println(httpCode);

    if (httpCode > 0) {
      Serial.print("Server response: ");
      Serial.println(http.getString());
    } else {
      Serial.print("HTTP error: ");
      Serial.println(http.errorToString(httpCode));
    }

    http.end();
  } else {
    Serial.println("HTTP initialization failed.");
  }

  Serial.println("===================================");
}
