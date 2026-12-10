const int SERVO = 13;

void servoWrite(int deg) {
  int us = map(deg, 0, 180, 500, 2400);
  ledcWrite(SERVO, us * 16383L / 20000);
}

void setup() {
  ledcAttach(SERVO, 50, 14);
  servoWrite(90);
  delay(1000);
}

void loop() {
  for (int a = 90; a <= 150; a++) { servoWrite(a); delay(15); }
  for (int a = 150; a >= 30; a--) { servoWrite(a); delay(15); }
  for (int a = 30; a <= 90; a++)  { servoWrite(a); delay(15); }
  delay(1000);
}
