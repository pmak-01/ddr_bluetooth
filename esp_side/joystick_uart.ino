#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <DabbleESP32.h>

int8_t x, y;
static unsigned long last = 0;

void setup() {
  Serial.begin(9600);
  Dabble.begin("Joystick");

  Serial1.begin(9600, SERIAL_8N1, RX, TX); // RX, TX
}

void loop() {
  Dabble.processInput();
  
  if (millis() - last >= 50) { 
    // 50 ms between writes ==> 20Hz
    last = millis();
    x = round(GamePad.getXaxisData() * 10);
    y = round(GamePad.getYaxisData() * 10);
    // Losing the second decimal place here but should be fine

    uint8_t packet[4] = {0xA5, (uint8_t)x, (uint8_t)y, (uint8_t)(0xA5 ^ x ^ y)};
    
    Serial1.write(packet, 4);
  }
}