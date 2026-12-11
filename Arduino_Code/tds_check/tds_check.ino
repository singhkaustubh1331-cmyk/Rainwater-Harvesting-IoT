#define TDS_PIN A0

float voltage = 0;
float tdsValue = 0;

void setup() {
  Serial.begin(115200);
}

void loop() {
  int analogValue = analogRead(TDS_PIN);

  // Convert analog reading to voltage
  voltage = analogValue * (3.3 / 1023.0);

  // Calculate approximate TDS in ppm
  tdsValue = (133.42 * voltage * voltage * voltage
              - 255.86 * voltage * voltage
              + 857.39 * voltage) * 0.5;

  Serial.print("Analog Value: ");
  Serial.print(analogValue);

  Serial.print(" | Voltage: ");
  Serial.print(voltage, 3);
  Serial.print(" V");

  Serial.print(" | TDS: ");
  Serial.print(tdsValue, 0);
  Serial.println(" ppm");

  delay(1000);
}
