#include <Wire.h>
#include <Adafruit_INA219.h>
Adafruit_INA219 ina;

// Left = TB6612 channel B, Right = channel A (matches the real wiring)
const int PWMA=32, AIN1=25, AIN2=33, PWMB=14, BIN1=27, BIN2=26;

void drive(int l, int r) {
  digitalWrite(AIN1, l > 0); digitalWrite(AIN2, l < 0);
  digitalWrite(BIN1, r > 0); digitalWrite(BIN2, r < 0);
  ledcWrite(PWMA, abs(l));   ledcWrite(PWMB, abs(r));
}

struct Step { int l, r; unsigned long ms; };
Step pattern[] = {
  { 100,  100, 3000}, {0, 0, 1000},   // forward
  {-100,  100, 2000}, {0, 0, 1000},   // turn left
  { 100, -100, 2000}, {0, 0, 1000},   // turn right
  {-100, -100, 3000}, {0, 0, 1000}    // backward
};
const int N = sizeof(pattern) / sizeof(pattern[0]);

int idx = 0;
unsigned long stepStart = 0, lastSample = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  if (!ina.begin()) { Serial.println("INA219 not found"); while (1) delay(10); }
  for (int p : {AIN1, AIN2, BIN1, BIN2}) pinMode(p, OUTPUT);
ledcAttach(PWMA, 20000, 8);
ledcAttach(PWMB, 20000, 8);
  delay(5000);                         // time to plug in the AA wire
  stepStart = millis();
  drive(pattern[0].l, pattern[0].r);
}

void loop() {
  unsigned long now = millis();
  if (now - stepStart >= pattern[idx].ms) {
    idx = (idx + 1) % N;
    stepStart = now;
    drive(pattern[idx].l, pattern[idx].r);
  }
  if (now - lastSample >= 10) {
    lastSample = now;
    Serial.printf("%lu,%.1f,%.2f\n", now, ina.getCurrent_mA(), ina.getBusVoltage_V());
  }
}