int8_t temp_x, temp_y;
// x and y have a range of below values:
int8_t x_min = -70, x_max = 60, y_min = -60, y_max = 70;
float max_step = 0.15;

bool read_packet(int8_t &x, int8_t &y) {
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

float normalize(int8_t val, int8_t mn, int8_t mx) {
  float low = mn, high = mx;
  if (val >= 0) {
    return constrain(val / high, 0, 1);
  }
  else {
    return constrain(val / -low, -1, 0);
  }
}

float slew_limiter(float curr, float nxt) {
  float diff = constrain(nxt - curr, -max_step, max_step);
  return curr + diff;
}

float filter(int8_t curr_val, float curr, bool is_x) {
  // curr_val is joystick x or y value (bounded -70, 60)
  // curr and nxt are bounded -1, 1
  float normalized;
  normalized = is_x? normalize(curr_val, x_min, x_max) : normalize(curr_val, y_min, y_max);
  return slew_limiter(curr, normalized);
}

void print_joystick() {
  Serial.print(x);
  Serial.print(" ");
  Serial.println(y);
}