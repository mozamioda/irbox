#include <BleGamepad.h>

#define ENC_A 32
#define ENC_B 33
#define GAS_PIN 25
#define BRAKE_PIN 26

// عدد النبضات من المنتصف إلى أقصى جهة (اضبطه بالخطوات أدناه)
int STEPS_PER_SIDE = 60;

// منطقة ميتة صغيرة حول المنتصف
const int DEADZONE = 2;

volatile long position = 0;
volatile uint8_t prevState = 0;

// جدول الترميز الرباعي: يتجاهل القراءات غير المنطقية
const int8_t QUAD_TABLE[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};

BleGamepad gamepad("Steering Wheel", "ESP32", 100);

float smoothed = 0;
unsigned long lastPrint = 0;

void IRAM_ATTR readEncoder() {
  uint8_t curr = (digitalRead(ENC_A) << 1) | digitalRead(ENC_B);
  position += QUAD_TABLE[(prevState << 2) | curr];
  prevState = curr;
}

void setup() {
  Serial.begin(115200);

  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(GAS_PIN, INPUT_PULLUP);
  pinMode(BRAKE_PIN, INPUT_PULLUP);

  prevState = (digitalRead(ENC_A) << 1) | digitalRead(ENC_B);
  attachInterrupt(digitalPinToInterrupt(ENC_A), readEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_B), readEncoder, CHANGE);

  gamepad.begin();
}

void loop() {
  if (gamepad.isConnected()) {
    long p = position;
    if (abs(p) <= DEADZONE) p = 0;
    p = constrain(p, -STEPS_PER_SIDE, STEPS_PER_SIDE);

    float target = map(p, -STEPS_PER_SIDE, STEPS_PER_SIDE, -32767, 32767);
    smoothed += (target - smoothed) * 0.3;
    gamepad.setLeftThumb((int)smoothed, 0);

    if (digitalRead(GAS_PIN) == LOW)   gamepad.press(BUTTON_1);
    else                               gamepad.release(BUTTON_1);

    if (digitalRead(BRAKE_PIN) == LOW) gamepad.press(BUTTON_2);
    else                               gamepad.release(BUTTON_2);
  }

  // طباعة العداد كل نصف ثانية للمعايرة
  if (millis() - lastPrint > 500) {
    Serial.println(position);
    lastPrint = millis();
  }
  delay(10);
}
