const int CH4_PIN  = A0;
const int CO_PIN   = A1;
const int ODOR_PIN = A2;
const int CH2O_PIN = A3;

void setup() {
  Serial.begin(115200);
  delay(1000);

#if defined(ESP32)
  analogReadResolution(12);

  analogSetPinAttenuation(CH4_PIN, ADC_11db);
  analogSetPinAttenuation(CO_PIN, ADC_11db);
  analogSetPinAttenuation(ODOR_PIN, ADC_11db);
  analogSetPinAttenuation(CH2O_PIN, ADC_11db);
#endif

  Serial.println("CH4,CO,Odor,CH2O");
}

void loop() {
  int ch4Value  = analogRead(CH4_PIN);
  int coValue   = analogRead(CO_PIN);
  int odorValue = analogRead(ODOR_PIN);
  int ch2oValue = analogRead(CH2O_PIN);

  Serial.print(ch4Value);
  Serial.print(",");
  Serial.print(coValue);
  Serial.print(",");
  Serial.print(odorValue);
  Serial.print(",");
  Serial.println(ch2oValue);

  delay(1000);
}