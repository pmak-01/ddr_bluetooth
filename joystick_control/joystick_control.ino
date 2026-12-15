#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <DabbleESP32.h>

float x, y;

void setup() {
  Serial.begin(115200);
  Dabble.begin("Joystick");

  Serial1.begin(115200, SERIAL_8N1, RX, TX);
}

void loop() {
  Dabble.processInput();
  x = GamePad.getXaxisData();
  y = GamePad.getYaxisData();
  
  Serial.print(x);
  Serial.print(", ");
  Serial.println(y);

  Serial1.print(x);
  Serial1.print(", ");
  Serial1.println(y);
}