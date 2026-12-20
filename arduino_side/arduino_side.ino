#include <SoftwareSerial.h>
SoftwareSerial espSerial(A0, A1);

// Input: UART and joystick
unsigned long last_packet, last_tick;
int8_t joystick_x, joystick_y; // from -70 to 60
float x=0, y=0; // [-1, 1]

// Kinematics
float v=0, omega=0; // robot body properties [-1, 1]
float v_l=0, v_r=0; // normalised wheel speeds [-1, 1]

// Actuation
int motor_l_speed = 0, motor_r_speed = 0; // motor speeds [0, 255]
bool forward_l = true, forward_r = true; // direction, true: forward / release, false: backward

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

    update_kinematics();

    drive(v_l, v_r);

    print_motor_speeds();
  }
}

void check_timeout(const unsigned long &last_packet) {
  // Timeout condition: stop if no signal for 200ms
  // in case of lost bluetooth connection etc.
  if (millis() - last_packet > 200) {
    x = 0; y = 0;
  }
}

void update_kinematics() {
  update_control_inputs(x, y, v, omega);
  update_norm_wheel_speeds(v, omega, v_l, v_r);
}

void drive(float v_l, float v_r) {
  update_motor_speeds(v_l, motor_l_speed, forward_l);
  actuate_motor(motor_l_speed, forward_l, true);
  
  update_motor_speeds(v_r, motor_r_speed, forward_r);
  actuate_motor(motor_r_speed, forward_r, false);
}