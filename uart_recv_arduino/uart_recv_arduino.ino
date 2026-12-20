#include <SoftwareSerial.h>
SoftwareSerial espSerial(A0, A1);

int8_t x, y, temp_x, temp_y;
// x and y have a range of below values:
int8_t x_min = -70, x_max = 60, y_min = -60, y_max = 70;
float max_step = 0.1;

unsigned long last_packet = 0, last_tick = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("Arduino is ready.");
  espSerial.begin(9600);
}

void loop() {  
  if (read_packet()) {
    last_packet = millis();
  }

  if (millis() - last_tick >= 20) {
    // control loop goes in here
    // exe every 20 ms ==> 50Hz
    last_tick = millis();


    Serial.print(x);
    Serial.print(" ");
    Serial.println(y);

    if (millis() - last_packet > 200) {
      // Timeout condition: stop if no signal for 200ms
      // in case of lost bluetooth connection etc.
      x = 0; y = 0;
    }
  }
}

bool read_packet() {
  static uint8_t buff[4];
  static uint8_t n = 0;
  bool full_read = false;

  while (espSerial.available()) {
    uint8_t b = espSerial.read();

    if (n == 0 && b != 0xA5) {
      // the first byte is not 0xA5 as expected, wait for packet to come to right place
      continue;
    }
    buff[n++] = b;
    
    if (n == 4) { // if packet fully read
      n = 0;
      if ((buff[0] ^ buff[1] ^ buff[2]) == buff[3]) {
        // checksum is valid
        x = (int8_t)buff[1];
        y = (int8_t)buff[2];
        full_read = true;
      }
    }
  }
  return full_read;
}