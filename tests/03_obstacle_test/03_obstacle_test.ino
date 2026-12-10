// Left = TB6612 channel B, Right = channel A (matches the real wiring)
const int PWMA=32, AIN1=25, AIN2=33, PWMB=14, BIN1=27, BIN2=26;
const int TRIG=5, ECHO=18, SERVO=13;

void servoWrite(int deg) {
  int us = map(deg, 0, 180, 500, 2400);
  ledcWrite(SERVO, us * 16383L / 20000);
}

void drive(int l, int r) {          // -255 to 255
  digitalWrite(AIN1, l > 0); digitalWrite(AIN2, l < 0);
  digitalWrite(BIN1, r > 0); digitalWrite(BIN2, r < 0);
  ledcWrite(PWMA, abs(l));   ledcWrite(PWMB, abs(r));
}

long distanceCm() {
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long t = pulseIn(ECHO, HIGH, 30000);
  return t == 0 ? 400 : t / 58;     // no echo = treated as clear
}

long look(int deg) {
  servoWrite(deg);
  delay(400);
  return distanceCm();
}

void setup() {
  for (int p : {AIN1, AIN2, BIN1, BIN2, TRIG}) pinMode(p, OUTPUT);
  pinMode(ECHO, INPUT);
  ledcAttach(PWMA, 1000, 8);
  ledcAttach(PWMB, 1000, 8);
  ledcAttach(SERVO, 50, 14);
  servoWrite(90);
  delay(5000);                       // time to step back
}

void loop() {
  if (distanceCm() > 25) { drive(180, 180); delay(60); return; }

  drive(0, 0);       delay(200);
  drive(-160, -160); delay(300);
  drive(0, 0);       delay(200);

  long left  = look(150);            // 150 should point to the car's left
  long right = look(30);
  look(90);                          // back to centre

  if (left > right) drive(-180, 180);   // turn left
  else              drive(180, -180);   // turn right
  delay(350);
  drive(0, 0);       delay(200);
}