// Left = TB6612 channel B, Right = channel A (matches the real wiring)
const int PWML=32, INL1=25, INL2=33;
const int PWMR=14, INR1=27, INR2=26;

void drive(int l, int r) {
  digitalWrite(INL1, l > 0); digitalWrite(INL2, l < 0);
  digitalWrite(INR1, r > 0); digitalWrite(INR2, r < 0);
  ledcWrite(PWML, abs(l));   ledcWrite(PWMR, abs(r));
}

void setup() {
  for (int p : {INL1, INL2, INR1, INR2}) pinMode(p, OUTPUT);
  ledcAttach(PWML, 1000, 8);
  ledcAttach(PWMR, 1000, 8);
  delay(5000);               // time to plug in the AA wire
}

void loop() {
  drive(150, 0);   delay(2000);   // left side forward
  drive(0, 0);     delay(1000);
  drive(-150, 0);  delay(2000);   // left side backward
  drive(0, 0);     delay(1000);
  drive(0, 150);   delay(2000);   // right side forward
  drive(0, 0);     delay(1000);
  drive(0, -150);  delay(2000);   // right side backward
  drive(0, 0);     delay(3000);
}