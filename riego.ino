const uint8_t PIN_SENSOR = A0;

int leerHumedad() {
  int crudo = analogRead(PIN_SENSOR);
  int pct = map(crudo, 0, 876, 0, 100);
  return constrain(pct, 0, 100);
}

void setup() {
  Serial.begin(9600);
}

void loop() {
  Serial.println(leerHumedad());
  delay(300);
}
