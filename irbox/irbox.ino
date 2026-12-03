#include <BleGamepad.h>

#define ENC_A 32
#define ENC_B 33
#define GAS_PIN 25
#define BRAKE_PIN 26

// عدد النبضات من أقصى اليسار إلى أقصى اليمين (عدّله حسب الإحساس)
const int STEPS_PER_LOCK = 120;

volatile long position = 0;

BleGamepad gamepad("Steering Wheel", "ESP32", 100);
BleGamepadConfig config;

// مقاطعة لقراءة المقود بسرعة وبدقة
void IRAM_ATTR readEncoder() {
  int a = digitalRead(ENC_A);
  int b = digitalRead(ENC_B);
  if (a == b) position++;
  else        position--;
}

void setup() {
  Serial.begin(115200);

  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(GAS_PIN, INPUT_PULLUP);
  pinMode(BRAKE_PIN, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(ENC_A), readEncoder, CHANGE);

  config.setControllerType(CONTROLLER_TYPE_GAMEPAD);
  config.setAxesMin(-32767);
  config.setAxesMax(32767);
  config.setButtonCount(2);
  config.setIncludeZAxis(false);
  gamepad.begin(&config);
}

void loop() {
  if (gamepad.isConnected()) {
    // تحويل الدوران إلى قيمة من -32767 إلى 32767
    long p = constrain(position, -STEPS_PER_LOCK, STEPS_PER_LOCK);
    int steering = map(p, -STEPS_PER_LOCK, STEPS_PER_LOCK, -32767, 32767);
    gamepad.setLeftThumb(steering, 0);

    // الأزرار: LOW يعني مضغوط
    if (digitalRead(GAS_PIN) == LOW)   gamepad.press(BUTTON_1);
    else                               gamepad.release(BUTTON_1);

    if (digitalRead(BRAKE_PIN) == LOW) gamepad.press(BUTTON_2);
    else                               gamepad.release(BUTTON_2);
  }
  delay(10);
}
