# Bluetooth-Controlled Differential Drive Robot

![image](gallery/display.jpeg)

A Bluetooth-enabled ESP32-C3 relays a phone joystick over UART to an Arduino Uno, which handles filtering, inverse kinematics and motor control for a differential drive robot.

[Demo video](https://github.com/user-attachments/assets/f208aa00-8eb3-4e09-94bd-5f969e7124bc)

## Key features
|Computation|Communication|Control|Power|Safety|
| ----------- | ----------- | -- | --|-|
|Arduino Uno | UART serial | Inverse kinematics for nonholonomic robot| L293D Motor Driver Shield|Slew limiter
|ESP32-C3 Dev Module| Bluetooth BLE | Differential drive|Power supply separation| Timeout check| 

## Summary of Engineering Challenges

|Problem|Solution|
|-------|--------|
|Communications reliability| Framed 4-byte data packet with XOR `checksum` byte for validation|
|Bluetooth connection loss| 200ms communications timeout, motors stopped|
|Abrupt joystick changes| Slew rate limiter|
|Out-of-bounds wheel velocities| Range desaturation|
|Non-ideal non-identical motors| Compensation for motors' minimum threshold speed|
|Electrical noise from motors| Separating motor and logic power supplies|

## 1. Hardware Architecture
![image](Logic_circuit.png)
_Logic\_circuit.png, motor driver and motors not shown_

![image](gallery/side.jpeg)
_Overview of logic hardware_

- An Arduino Uno serves as the main microcontroller to control the motors. A motor driver shield is mounted on top of it (not pictured in the schematic). Details of the shield pinout are shown here ([lastminuteengineers.com](https://lastminuteengineers.com/l293d-motor-driver-shield-arduino-tutorial/))
    - Note on UART: The motor driver shield that I have occupies the RX and TX pins (0 and 1), but does not pass them through. Hence, I am using the A0 and A1 pins as RX and TX pins respectively with the `SoftwareSerial` library. A1 is left unconnected since the Uno does not transmit in this project.
- An ESP32-C3 Dev Module is used for Bluetooth communication. Its TX pin is connected to the Arduino's RX pin. It shares a common GND with the Arduino (essential for UART).
- A 9V battery serves as the power source for the above two MCUs. A Power Supply Unit (red in the schematic) is used to convert this to 5V and GND rails. This is important to prevent overvoltage at the ESP32-C3's 5V `Vin` pin, which is not voltage regulated.
- A second 9V battery (not shown on schematic) is used to power the motor driver shield.
- Two separate 9V batteries were used to decouple the logic units and the motors. In this manner, **noise from the motors does not disturb computations running on the MCUs**.

## 2. Software Architecture & Implementation

![image](gallery/Software_arch.png)
_Software architecture visualization_

### 2.1 UART
The Universal Asynchronous Receiver-Transmitter (UART) protocol was used to transmit joystick data from the ESP32-C3 to the Arduino.

#### 2.1.1 ESP32-side UART
On the Android phone, the Dabble app provides a virtual joystick through its `GamePad` option. The ESP32-C3 connects to Dabble on the phone via Bluetooth BLE. The `DabbleESP32` library provides an easy pathway to do this.

![image](gallery/dabble_joystick_annotated.png)
_Dabble joystick, annotated to show axes_

At a frequency of 20Hz, the ESP32 processes data from the controller and sends it to the Arduino via UART. Two `float` values with 2dp precision are received: `X` and `Y` positions of the joystick on the Dabble app. These numbers are bounded on asymmetric intervals: `[-7, 6]` for `X` and `[-6, 7]` for `Y`. These are then mapped to `[-70, 60]` and `[-60, 70]` respectively by multiplying by 10. 

A 4-byte packet was devised for UART communication. All bytes of the packet are casted unsigned integers `uint8_t`.
- **Byte 1:** A constant `0xA5 = 165`. This is beyond the ranges of the actual data values. It signifies the start of a packet.
- **Byte 2:** `X`, casted as `uint8_t` integer. This loses the 2nd dp of precision, but is an acceptable tradeoff because it can fit in 1 byte (8 bits).
- **Byte 3:** `Y`, processed to `uint8_t` in a similar manner
- **Byte 4:** `checksum` $= X \oplus Y \oplus 0\text{xA}5$. At the receiving end, this can be checked to ensure that the data is not corrupted.

#### 2.1.2 Arduino-side UART
After checking that the start byte is `0xA5`, the received 4 bytes are first inserted into a `uint8_t` buffer and then the byte `checksum` is confirmed to be valid.

### 2.2 Input Processing and Filtering

On the Arduino, once a packet is fully read, it is processed:
- A normalizing function maps both `X` and `Y` variables to the interval `[-1, 1]`
- A slew limiter ensures that the maximum change per received packet is $0.15$.
- If no data is received for 200ms, both `X` and `Y` go to 0. This could be when the bluetooth connection is lost, or the data stream is corrupted. This ensures that the robot immediately stops in a controlled manner.

### 2.3 Inverse Kinematics

This robot is a non-holonomic robot i.e. it cannot move sideways. It needs differential drive. It requires two control inputs: the linear velocity $v$ and the angular velocity (yaw rate) $\omega$. This model is convenient, because the joystick axes map directly onto these inputs.
- The joystick `Y` axis (range `[-1, 1]`) directly maps to $v$ (range `[-1, 1]`)
    - $v=Y$
- The joystick `X` axis (range `[-1, 1]`) is associated to $\omega$ (range `[-1, 1]`).
    - As per convention, we define that anti-clockwise rotation (-ve `X`) is +ve $\omega$
    - $\omega=-X$
- Note that $v, \omega$ are normalized variables with arbitrary units. These **describe the motion of the robot chassis**


Yet another pair of normalized variables with range `[-1, 1]` is defined: $v_L, v_R$ corresponding to the rotational velocity of the left and right wheel's motor respectively. The inverse kinematics (IK) equations are as follows

$v_L = v-\omega$

$v_R = v+\omega$

**Examples**
- When $v=0, \omega \neq0$, we expect no linear velocity. Here $v_L=-\omega=-v_R$ i.e. opposite direction of wheels resulting in rotation of the chassis about its axis.
- Similarly $v\neq0, \omega=0$, results in linear motion since the wheels turn at the same rotational velocity.
- When both $v\neq0, \omega\neq0$, the robot turns along the arc of a circle about an Instantaneous Centre of Curvature (ICC). This apparent circle has radius proportional to $\frac{v}{\omega}$. Hence the ratio between these two variables is important for its path.

**Range desaturation**

From the formulae, it is apparent that $v_L, v_R$ have a range `[-2, 2]` which is beyond the desired normalized range. They cannot simply be clipped with the `constrain` function because the ratio between them defines the path curvature and must be maintained. So, when one (or both) of them exceeds 1 in magnitude, both are divided by the variable with this larger magnitude, to bring it back to the required range.

### 2.4 Actuation

The `AFMotor_R4` library was used for motor control, since it was compatible with my motor shield. It presents two convenient functions for DC motors: `run(uint8_t cmd)` and `setSpeed(uint8_t speed)`.

For each motor, `bool is_forward` denotes direction and `int motor_speed` denotes speed. The sign of $v_i$ determines the direction command, and its magnitude maps to the speed.

- **Motor dead zone:** Ideally, a DC motor accepts speeds in the range $[0, 255]$. In practice, at lower speeds (approximately 90–120), the current may be below the threshold required to start rotation. Therefore, the nonzero speed range is from $\text{motor\_speed}_{\min}=120$ to $\text{motor\_speed}_{\max}=255$.

$$
\text{is\_forward} =
\begin{cases}
\text{true} & \text{if } v_i \geq 0, \\
\text{false} & \text{otherwise}.
\end{cases}
$$

$$
\text{motor\_speed} =
\begin{cases}
0 & \text{if } |v_i| < 0.1, \\
\text{motor\_speed}_{\min} + |v_i| \cdot \text{headroom} & \text{otherwise}.
\end{cases}
$$

where
$\text{headroom} = \text{motor\_speed}_{\max} - \text{motor\_speed}_{\min}$.

These values are then mapped to commands for the motor driver functions.

For `run`:

$$
\text{cmd} =
\begin{cases}
\text{RELEASE} & \text{if } \text{motor\_speed} = 0, \\
\text{FORWARD} & \text{if } \text{motor\_speed} \neq 0 \text{ and } \text{is\_forward} = \text{true}, \\
\text{BACKWARD} & \text{if } \text{motor\_speed} \neq 0 \text{ and } \text{is\_forward} = \text{false}.
\end{cases}
$$

`setSpeed` is called with $\text{motor\_speed}$ as an argument only if $\text{motor\_speed} \neq 0$.

This ensures that no power is supplied to the motor when it is meant to be off.

## 3. Results & Demonstration
- The Bluetooth communication with the Dabble app was quick and easy to setup. Initially, the `Vin` was insufficient (~4.5V instead of 5V) to initialize the Bluetooth module although the MCU switched on. This was fixed by swapping the batteries.
- The UART communication was first tested. Initially, different Serial baud rates caused bytes to drop. Later, I decided to maintain both the Arduino and ESP32 at 9600 baud, and implemented packet framing to ensure that only uncorrupted packets were used for input.
- The 50Hz control loop, paired with the slew-rate limiter, ensured smooth motion of the motors. There was no jitter.

## 4. Future Improvements
This is currently an open-loop system. In the future, some feedback sensor should be installed.
- An IMU could be connected for odometry. This feedback could be used to travel fixed distances in specific directions.
- Rotary encoders could be installed on the motors to better set the speed and even number of rotations.
- A (depth) camera could be installed for SLAM, however this is very computationally-intensive and would probably not run on an Arduino Uno itself.

---
#### AI Usage
In general, Claude Sonnet 5.5 and 5.6 was used to explain new concepts like UART, explore robotics terms such as differential drive and formalize the inverse kinematics. I wrote all the code myself and asked Claude to review and suggest optimizations right before flashing it. It helped me encapsulate the code into separate files based on functions. I wrote this `readme.md` myself, and got Claude to suggest cosmetic edits and write the opening one-liner. ChatGPT helped restructure this `readme.md`.
