#include <BleGamepad.h>

#define ENC_A 32
#define ENC_B 33
#define GAS_PIN 25
#define BRAKE_PIN 26

// عدد النبضات من أقصى اليسار إلى أقصى اليمين (عدّله حسب الإحساس)
const int STEPS_PER_LOCK = 25;

// منطقة ميتة حول المنتصف
const int DEADZONE = 7;

// عدد القراءات المتتالية المطلوبة لقبول تغيير الحالة (4 × 0.5ms = 2ms)
const uint8_t STABLE_COUNT = 4;

volatile long position = 0;

volatile uint8_t stableA = 0, stableB = 0;
volatile uint8_t countA = 0, countB = 0;
volatile uint8_t lastState = 0;

// جدول الترميز الرباعي
const int8_t QUAD_TABLE[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};

hw_timer_t *timer = NULL;

BleGamepad gamepad("Steering Wheel", "ESP32", 100);

float smoothed = 0;

// يعمل كل 0.5 ميلي ثانية
void IRAM_ATTR onTimer() {
  uint8_t rawA = digitalRead(ENC_A);
  uint8_t rawB = digitalRead(ENC_B);

  // تأكيد A
  if (rawA != stableA) {
    if (++countA >= STABLE_COUNT) {
      stableA = rawA;
      countA = 0;
    }
  } else {
    countA = 0;
  }

  // تأكيد B
  if (rawB != stableB) {
    if (++countB >= STABLE_COUNT) {
      stableB = rawB;
      countB = 0;
    }
  } else {
    countB = 0;
  }

  // فك الترميز الرباعي على الحالة المستقرة فقط
  uint8_t curr = (stableA << 1) | stableB;
  if (curr != lastState) {
    position += QUAD_TABLE[(lastState << 2) | curr];
    lastState = curr;
  }
}

void setup() {
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(GAS_PIN, INPUT_PULLUP);
  pinMode(BRAKE_PIN, INPUT_PULLUP);

  stableA = digitalRead(ENC_A);
  stableB = digitalRead(ENC_B);
  lastState = (stableA << 1) | stableB;

  timer = timerBegin(1000000);
  timerAttachInterrupt(timer, &onTimer);
  timerAlarm(timer, 500, true, 0);

  gamepad.begin();
}

void loop() {
  if (gamepad.isConnected()) {
    noInterrupts();
    long p = position;
    interrupts();

    // عكس اتجاه المقود: يسار يلف يسار، ويمين يلف يمين
    p = -p;

    if (abs(p) <= DEADZONE) p = 0;
    p = constrain(p, -STEPS_PER_LOCK, STEPS_PER_LOCK);

    float target = ((float)p / STEPS_PER_LOCK) * 32767.0;
    smoothed += (target - smoothed) * 0.3;
    gamepad.setLeftThumb((int16_t)smoothed, 0);

    // عكس منطق الأزرار: الترك يوصل، والضغط يفصل
    if (digitalRead(GAS_PIN) == HIGH)   gamepad.press(BUTTON_1);
    else                                gamepad.release(BUTTON_1);

    if (digitalRead(BRAKE_PIN) == HIGH) gamepad.press(BUTTON_2);
    else                                gamepad.release(BUTTON_2);
  }
  delay(10);
}
