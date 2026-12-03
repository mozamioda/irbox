#include <BleGamepad.h>

#define ENC_A 32
#define ENC_B 33
#define GAS_PIN 25
#define BRAKE_PIN 26

const int STEPS_PER_LOCK = 120;

volatile long position = 0;

BleGamepad gamepad("Steering Wheel", "ESP32", 100);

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

  gamepad.begin();
}

void loop() {
  if (gamepad.isConnected()) {
    long p = constrain(position, -STEPS_PER_LOCK, STEPS_PER_LOCK);
    int steering = map(p, -STEPS_PER_LOCK, STEPS_PER_LOCK, -32767, 32767);
    gamepad.setLeftThumb(steering, 0);

    if (digitalRead(GAS_PIN) == LOW)   gamepad.press(BUTTON_1);
    else                               gamepad.release(BUTTON_1);

    if (digitalRead(BRAKE_PIN) == LOW) gamepad.press(BUTTON_2);
    else                               gamepad.release(BUTTON_2);
  }
  delay(10);
}
