#include <BleGamepad.h>

#define ENC_A 32
#define ENC_B 33
#define GAS_PIN 25
#define BRAKE_PIN 26

// عدد النبضات من أقصى اليسار إلى أقصى اليمين (عدّله حسب الإحساس)
const int STEPS_PER_LOCK = 60;

// منطقة ميتة حول المنتصف لمنع الاهتزاز
const int DEADZONE = 5;

// مدة تجاهل النبضات الكاذبة (ميلي ثانية)
const unsigned long DEBOUNCE_MS = 8;

volatile long position = 0;
volatile unsigned long lastInterruptTime = 0;

BleGamepad gamepad("Steering Wheel", "ESP32", 100);

void IRAM_ATTR readEncoder() {
  unsigned long now = millis();
  if (now - lastInterruptTime < DEBOUNCE_MS) return;
  lastInterruptTime = now;

  // تأكيد القراءة: نتأكد أن A ما زال على حالته بعد فترة قصيرة
  int a1 = digitalRead(ENC_A);
  delayMicroseconds(50);
  int a2 = digitalRead(ENC_A);
  if (a1 != a2) return;

  int b = digitalRead(ENC_B);
  if (a1 == b) position++;
  else         position--;
}

float smoothed = 0;

void setup() {
  Serial.begin(115200);

  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(GAS_PIN, INPUT_PULLUP);
  pinMode(BRAKE_PIN, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(ENC_A), readEncoder, CHANGE);

  gamepad.begin();
}

void loop() {
  if (gamepad.isConnected()) {
    long p = position;

    // تطبيق المنطقة الميتة
    if (abs(p) <= DEADZONE) p = 0;

    // حصر القيمة ضمن الحد الأقصى
    p = constrain(p, -STEPS_PER_LOCK, STEPS_PER_LOCK);

    // تحويل إلى قيمة الجويستيك
    float target = map(p, -STEPS_PER_LOCK, STEPS_PER_LOCK, -32767, 32767);

    // تنعيم الحركة: كل قراءة تقترب تدريجياً من الهدف
    smoothed += (target - smoothed) * 0.3;

    gamepad.setLeftThumb((int)smoothed, 0);

    if (digitalRead(GAS_PIN) == LOW)   gamepad.press(BUTTON_1);
    else                               gamepad.release(BUTTON_1);

    if (digitalRead(BRAKE_PIN) == LOW) gamepad.press(BUTTON_2);
    else                               gamepad.release(BUTTON_2);
  }
  delay(10);
}
