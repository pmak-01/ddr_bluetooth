#include <SoftwareSerial.h>
SoftwareSerial espSerial(A0, A1);

int8_t joystick_x, joystick_y; // from -70 to 60
float x=0, y=0; // [-1, 1]

unsigned long last_packet, last_tick;

void setup() {
  Serial.begin(9600);
  espSerial.begin(9600);
}

void loop() {

  // Joystick
  if (read_packet(joystick_x, joystick_y)) {
    last_packet = millis();
    x = filter(joystick_x, x, true);
    y = filter(joystick_y, y, false);
  }

  if (millis() - last_tick >= 20) {
    // control loop goes in here
    // exe every 20 ms ==> 50Hz
    last_tick = millis();
    check_timeout(last_packet);

    print_joystick();
  }
}

void check_timeout(const unsigned long &last_packet) {
  // Timeout condition: stop if no signal for 200ms
  // in case of lost bluetooth connection etc.
  if (millis() - last_packet > 200) {
    x = 0; y = 0;
  }
}

void print_joystick() {
  Serial.print(x);
  Serial.print(" ");
  Serial.println(y);
}