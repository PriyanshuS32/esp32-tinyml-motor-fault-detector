#include <Wire.h>
#include <Adafruit_INA219.h>
Adafruit_INA219 ina;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  if (!ina.begin()) { Serial.println("INA219 not found"); while (1) delay(10); }
}

void loop() {
  Serial.printf("%.2f V, %.1f mA\n", ina.getBusVoltage_V(), ina.getCurrent_mA());
  delay(200);
}
