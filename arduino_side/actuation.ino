#include <AFMotor_R4.h>
AF_DCMotor motor_l(1);
AF_DCMotor motor_r(4);

int min_motor_speed = 120, max_motor_speed = 255;
int headroom = max_motor_speed - min_motor_speed;

void update_motor_speeds(const float &v_motor, int &motor_speed, bool &is_forward) {
  if (abs(v_motor) < 0.1) {
    // do not even try to actuate when v_motor is 0
    motor_speed = 0;
  }
  else {
    motor_speed = abs(v_motor)*headroom + min_motor_speed;
  }
  is_forward = v_motor >= 0;
}

void actuate_motor(int motor_speed, bool is_forward, bool is_left) {
  if (is_left) {
    if (motor_speed == 0) {
      motor_l.run(RELEASE);
    }
    else {
      is_forward? motor_l.run(FORWARD) : motor_l.run(BACKWARD);
      motor_l.setSpeed(motor_speed);
    }
  }
  else {
    if (motor_speed == 0) {
      motor_r.run(RELEASE);
    }
    else {
      is_forward? motor_r.run(FORWARD) : motor_r.run(BACKWARD);
      motor_r.setSpeed(motor_speed);
    }
  }
}

void print_motor_speeds() {
  Serial.print(motor_l_speed);
  Serial.print(" ");
  Serial.println(motor_r_speed);
}