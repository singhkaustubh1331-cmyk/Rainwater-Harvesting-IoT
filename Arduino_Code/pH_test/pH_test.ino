// pH sensor (ADIY analog board) with NodeMCU ESP8266
// Output is always limited to 0-14 pH.
// Wiring: OUTPUT+ -> A0, OUTPUT- -> GND, 9V(-) -> GND (common ground)

#define PH_PIN A0

const float VREF    = 3.3;    // NodeMCU A0 full scale (onboard divider)
const int   ADC_RES = 1024;   // 10-bit ADC
const int   SAMPLES = 30;

// ---- CALIBRATION: replace with YOUR measured voltages ----
// Defaults are from the datasheet.
float V_PH4 = 1.50;   // voltage in pH 4 buffer
float V_PH7 = 2.00;   // voltage in pH 7 buffer
float V_PH9 = 2.50;   // voltage in pH 9 buffer
// ----------------------------------------------------------

// Voltage limits that mean "sensor not working properly"
const float V_MIN_VALID = 0.30;
const float V_MAX_VALID = 3.20;

// Sort samples and average the middle ones to reject noise
float readVoltage() {
  int buf[SAMPLES];
  for (int i = 0; i < SAMPLES; i++) {
    buf[i] = analogRead(PH_PIN);
    delay(10);
  }
  for (int i = 0; i < SAMPLES - 1; i++) {
    for (int j = i + 1; j < SAMPLES; j++) {
      if (buf[i] > buf[j]) {
        int t = buf[i]; buf[i] = buf[j]; buf[j] = t;
      }
    }
  }
  long sum = 0;
  int count = 0;
  for (int i = SAMPLES / 4; i < SAMPLES - SAMPLES / 4; i++) {
    sum += buf[i];
    count++;
  }
  return (sum / (float)count) * VREF / ADC_RES;
}

float voltageToPH(float v) {
  float ph;
  if (v <= V_PH7) {
    ph = 7.0 + (v - V_PH7) * (7.0 - 4.0) / (V_PH7 - V_PH4);
  } else {
    ph = 7.0 + (v - V_PH7) * (9.0 - 7.0) / (V_PH9 - V_PH7);
  }
  return constrain(ph, 0.0, 14.0);   // never outside 0-14
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\npH Sensor - NodeMCU ESP8266");
}

void loop() {
  float voltage = readVoltage();

  Serial.print("Voltage: ");
  Serial.print(voltage, 3);
  Serial.print(" V  |  ");

  if (voltage < V_MIN_VALID || voltage > V_MAX_VALID) {
    Serial.println("pH: -- (sensor fault: check power, GND, BNC, probe)");
  } else {
    Serial.print("pH: ");
    Serial.println(voltageToPH(voltage), 2);
  }

  delay(1000);
}
