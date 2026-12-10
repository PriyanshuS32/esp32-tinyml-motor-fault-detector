#include <Wire.h>
#include <Adafruit_INA219.h>
#include <PriyanshuSaha32-project-1_inferencing.h>

Adafruit_INA219 ina;

// Left = TB6612 channel B, Right = channel A
const int PWMA = 32, AIN1 = 25, AIN2 = 33, PWMB = 14, BIN1 = 27, BIN2 = 26;

struct Step {
  int l, r;
  unsigned long ms;
};

Step pattern[] = {
  { 100,  100, 3000}, {0, 0, 1000},   // forward
  {-100,  100, 2000}, {0, 0, 1000},   // turn left
  { 100, -100, 2000}, {0, 0, 1000},   // turn right
  {-100, -100, 3000}, {0, 0, 1000}    // backward
};
const int N = sizeof(pattern) / sizeof(pattern[0]);

int idx = 0;
unsigned long stepStart = 0;
unsigned long lastSampleUs = 0;

static float features[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];
static size_t featureIx = 0;
static float lastGoodCurrent = 0.0f;
static float lastGoodVoltage = 6.10f;

void drive(int l, int r) {
  digitalWrite(AIN1, l > 0);
  digitalWrite(AIN2, l < 0);
  digitalWrite(BIN1, r > 0);
  digitalWrite(BIN2, r < 0);
  ledcWrite(PWMA, abs(l));
  ledcWrite(PWMB, abs(r));
}

int raw_feature_get_data(size_t offset, size_t length, float *out_ptr) {
  memcpy(out_ptr, features + offset, length * sizeof(float));
  return 0;
}

void readCleanSensors(float &mA, float &v) {
  float raw_mA = ina.getCurrent_mA();
  float raw_v = ina.getBusVoltage_V();

  // Filter obvious INA219 glitches seen during bench tests
  bool bad_c = (raw_mA < -100.0f) || (raw_mA > 1000.0f) || (raw_mA <= 0.5f && raw_v < 5.9f);
  bool bad_v = (raw_v <= 0.1f) || (raw_v > 7.5f);

  if (!bad_c) {
    lastGoodCurrent = raw_mA;
  }
  if (!bad_v) {
    lastGoodVoltage = raw_v;
  }

  mA = lastGoodCurrent;
  v = lastGoodVoltage;
}

void runInferenceWindow() {
  signal_t signal;
  signal.total_length = EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
  signal.get_data = &raw_feature_get_data;

  ei_impulse_result_t result = { 0 };
  EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
  if (res != EI_IMPULSE_OK) {
    Serial.printf("ERR: run_classifier failed (%d)\n", res);
    return;
  }

  float score_normal = 0.0f;
  float score_fault = 0.0f;

  for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
    const char *label = result.classification[ix].label;
    float val = result.classification[ix].value;
    if (strcasecmp(label, "normal") == 0) {
      score_normal = val;
    } else if (strcasecmp(label, "fault") == 0) {
      score_fault = val;
    }
  }

  Serial.printf("NORMAL: %.2f | FAULT: %.2f -> %s\n",
                score_normal,
                score_fault,
                (score_fault >= score_normal) ? "FAULT" : "NORMAL");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  if (!ina.begin()) {
    Serial.println("INA219 not found");
    while (1) delay(10);
  }

  for (int p : {AIN1, AIN2, BIN1, BIN2}) {
    pinMode(p, OUTPUT);
  }

  ledcAttach(PWMA, 20000, 8);
  ledcAttach(PWMB, 20000, 8);

  delay(5000);  // time to plug in the AA + wire
  stepStart = millis();
  drive(pattern[0].l, pattern[0].r);
  lastSampleUs = micros();
}

void loop() {
  unsigned long nowMs = millis();
  if (nowMs - stepStart >= pattern[idx].ms) {
    idx = (idx + 1) % N;
    stepStart = nowMs;
    drive(pattern[idx].l, pattern[idx].r);
  }

  // Sample at 100 Hz (10,000 us = 10 ms)
  unsigned long nowUs = micros();
  if (nowUs - lastSampleUs >= 10000UL) {
    lastSampleUs += 10000UL;

    float mA, v;
    readCleanSensors(mA, v);

    if (featureIx + 1 < EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) {
      features[featureIx++] = mA;
      features[featureIx++] = v;
    }

    if (featureIx >= EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) {
      featureIx = 0;
      runInferenceWindow();
    }
  }
}