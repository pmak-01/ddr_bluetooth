/**
  * DDR is a nonholonomic robot -- cannot move sideways
  * Two control inputs - linear velocity v and angular velocity (yaw rate) omega
  * Joystick y-axis mapped to v [-1, 1]
  * Joystick x-axis mapped to omega [-1, 1]
    * ACW rotation of robot body is +ve omega, which is -ve x-axis
  * Translated to normalised rotational speeds of the left and right wheels
    * v_l = v - omega*L/2
    * v_r = v + omega*L/2
    * Here w is the axle length (wheel to wheel width)
    * Acc. to Claude, the L/2 factor can just be a constant, I choose it to just be 1
    * So, v_l = v - omega, v_r = v + omega (currently bounds [-sqrt(2), sqrt(2)])
    * To normalise again, simply divide both by 1/sqrt(2)
*/

void update_control_inputs(
  const float &x, 
  const float &y, 
  float &v, 
  float &omega
) {
  v = y;
  omega = -x;
}

void update_norm_wheel_speeds(
  const float &v, 
  const float &omega, 
  float &v_l, 
  float &v_r
) {
  v_l = v - omega;
  v_r = v + omega;
  float t = max(abs(v_l), abs(v_r));
  if (t > 1) {
    v_l /= t;
    v_r /= t;
  }
}

void print_kinematics() {
  Serial.print(v_l);
  Serial.print(" ");
  Serial.println(v_r);
}