void setup() {
  Serial.begin(9600);
  pinMode(9, INPUT_PULLUP);
}

void loop() {
  Serial.print("LDR: ");   Serial.print(analogRead(A0));
  Serial.print("  X: ");   Serial.print(analogRead(A1));
  Serial.print("  Y: ");   Serial.print(analogRead(A2));
  Serial.print("  Tilt: "); Serial.println(digitalRead(9));
  delay(300);
}