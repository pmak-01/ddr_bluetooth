#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <DabbleESP32.h>

float x, y;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Dabble.begin("Joystick");
}

void loop() {
  
  // put your main code here, to run repeatedly:
  Dabble.processInput();
  x = GamePad.getXaxisData();
  Serial.print("x axis: ");
  Serial.println(x);

  y = GamePad.getYaxisData();
  Serial.print("y axis: ");
  Serial.println(y);

  Serial.println();
  delay(250);
}
