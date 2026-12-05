# PROS + LemLib Template

Most configuration is in `src/Headers/globals.hpp`. Driver code goes in `src/main.cpp` and `src/Definitions/controllerHub.cpp`. Logging is in `src/Definitions/logging.cpp`.

## TL;DR

1. **Ports:** set your motor, IMU, and rotation sensor ports in `globals.hpp`. A negative port reverses the device.
2. **Drivetrain:** set track width, wheel size, and wheel RPM.
3. **Drive code:** add `chassis.arcade(...)` to `opcontrol()`.
4. **Tracking wheels:** set the wheel size and measure the offset from the robot's center.
5. **Test odometry** by pushing the robot by hand and watching the pose. Fix directions with a minus sign on the port.
6. **Tune PID** (`lateralController` and `angularController`). Change one value at a time.
7. **Add devices:** define motors, ADI devices (pistons, bumpers), and sensors in `globals.hpp`.
8. **Add controls:** declare in `controllerHub.hpp`, define in `controllerHub.cpp`.
9. **Logging:** print the pose to the terminal over USB, or write it to the SD card.

---

## 1. Ports

Set each port to match your robot. A **negative port reverses** that device.

```cpp
inline pros::MotorGroup leftDrivetrain({1, 2}, pros::v5::MotorGears::blue);
inline pros::MotorGroup rightDrivetrain({3, 4}, pros::v5::MotorGears::blue);

inline pros::Imu IMU(5);
inline pros::Rotation horizontalRotationSensor(7);  // left and right
inline pros::Rotation verticalRotationSensor(8);    // front and back
```

If the robot drives backward when you push the stick forward, flip the signs on the drive motors. The gearset (`red` = 100, `green` = 200, `blue` = 600 RPM) must match your cartridges.

## 2. Drivetrain

```cpp
inline lemlib::Drivetrain drivetrain(&leftDrivetrain, &rightDrivetrain,
    12.5,                        // track width
    lemlib::Omniwheel::NEW_275,  // wheel size
    200,                         // RPM
    2);                          // horizontal drift (leave at 2)
```

- **Track width:** distance in inches between the center of the left wheels and the center of the right wheels.
- **Wheel size:** pick the matching `lemlib::Omniwheel::` value for your drive wheels.
- **RPM:** the speed of the **wheels**, which is motor RPM times your gear ratio. With blue motors and no external gearing this is 600.

## 3. Drivetrain control (opcontrol)

In `main.cpp`, drive the chassis inside the `opcontrol()` loop:

```cpp
void opcontrol() {
    leftDrivetrain.set_brake_mode(pros::E_MOTOR_BRAKE_COAST);
    rightDrivetrain.set_brake_mode(pros::E_MOTOR_BRAKE_COAST);

    while (true) {
        int leftY = master.get_analog(buttons::LY);
        int rightX = master.get_analog(buttons::RX);

        chassis.arcade(leftY, rightX);   // left stick drives, right stick turns

        controllerHub();                 // buttons for mechanisms
        pros::delay(20);
    }
}
```

Other drive modes:

```cpp
chassis.tank(master.get_analog(buttons::LY), master.get_analog(buttons::RY));
chassis.curvature(leftY, rightX);   // arcade that turns less when stopped
```

- Always keep `pros::delay(20)` in the loop.
- Use `COAST` for driving. For autonomous, set `E_MOTOR_BRAKE_BRAKE` in `autonomous()` so the robot stops more precisely.

## 4. Tracking wheels and offsets

```cpp
inline lemlib::TrackingWheel horizontalTrackingWheel(&horizontalRotationSensor, lemlib::Omniwheel::NEW_2, 0);
inline lemlib::TrackingWheel verticalTrackingWheel(&verticalRotationSensor, lemlib::Omniwheel::NEW_2, 0);
```

The two arguments after the sensor are the **wheel size** and the **offset**.

- **Wheel size:** match your tracking wheels (for example `NEW_2` for a 2" omni).
- **Offset:** the distance in inches from the robot's center of rotation to the tracking wheel. It is `0` in the template, so you need to measure it.

| Wheel | Positive offset | Negative offset |
|---|---|---|
| Vertical (measures forward/back) | right of center | left of center |
| Horizontal (measures left/right) | in front of center | behind center |

The names describe what the wheel **measures**, not where it is mounted. The vertical wheel goes in the first slot of `OdomSensors` and the horizontal wheel in the third.

## 5. Tune odometry

Do this before PID. Bad odometry can't be fixed by tuning.

Print the pose to the terminal (see Section 11) and **push the robot by hand** with the motors idle:

| Push | Expected |
|---|---|
| Forward | Y goes up |
| Right | X goes up |
| Spin in place | Only Theta changes |

- If a direction is backward, put a minus sign on that sensor's port.
- If X and Y are swapped, the wheels are in the wrong slots.
- If X or Y drifts while spinning in place, the offset is wrong or has the wrong sign.

`setPose(0, 0, 0)` faces **+Y**. Heading 0 is forward and increases clockwise (90 = right).

## 6. Tune PID

There are two controllers: `lateralController` (driving) and `angularController` (turning). The default values are tuned for a different robot, so retune them for yours. Change one value per test and use the same test move each time, like `moveToPoint(0, 24, 3000)` and `turnToHeading(90, 2000)`.

| Problem | Fix |
|---|---|
| Stops short | Add a small kI (0.1 to 0.3) or raise kP |
| Overshoots | Raise kD, or lower kP or kI |
| Oscillates or buzzes | kP or kD is too high |
| Always ends about 1" off | Check the small error range (the exit range) |

## 7. Adding motors

Define every device in `globals.hpp` as `inline`, then use it from any file that includes `globals.hpp`. Place new devices above the `chassis` object, and don't reuse a port.

```cpp
inline pros::Motor intake(9, pros::v5::MotorGears::green);           // negative port = reversed
inline pros::MotorGroup lift({10, -11}, pros::v5::MotorGears::red);
```

```cpp
intake.move(127);                 // -127 to 127 (percent of full power)
intake.move_velocity(100);        // target RPM
intake.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);   // hold position when stopped
intake.get_actual_velocity();     // current RPM
lift.get_position();              // encoder position in degrees
lift.tare_position();             // reset position to 0
```

## 8. ADI (three-wire) devices

ADI devices plug into the three-wire ports on the brain, which are labeled **A to H**. Define them with the letter, as a `char`.

```cpp
inline pros::adi::DigitalOut piston('A');
inline pros::adi::DigitalIn bumper('B');
```

### Pneumatics (`DigitalOut`)

```cpp
piston.set_value(true);    // extend
piston.set_value(false);   // retract
```

Toggle with a button (declare `bool pistonState = false;` once, outside the loop):

```cpp
if (master.get_digital_new_press(buttons::B)) {
    pistonState = !pistonState;
    piston.set_value(pistonState);
}
```

The starting state is `false`. Pass a second argument for another start state: `pros::adi::DigitalOut piston('A', true);`.

### Bumper and limit switches (`DigitalIn`)

```cpp
bool pressed = bumper.get_value();       // true while pressed
bool justPressed = bumper.get_new_press();   // true once per press
```

Typical use is stopping a mechanism at its limit:

```cpp
if (bumper.get_value()) lift.move(0);
```

### Other ADI sensors

| Device | Class | Useful methods |
|---|---|---|
| Potentiometer | `pros::adi::Potentiometer pot('C', pros::E_ADI_POT_V2);` | `get_angle()` |
| Light sensor / line tracker | `pros::adi::AnalogIn light('D');` | `get_value()` (0 to 4095) |
| Quadrature encoder | `pros::adi::Encoder enc('E', 'F');` | `get_value()`, `reset()` |
| Ultrasonic | `pros::adi::Ultrasonic sonar('G', 'H');` | `get_value()` |

Encoders and ultrasonics use **two** ports, and the pair must be adjacent (A and B, C and D, and so on). For light sensors and line trackers, print the value over a light and a dark surface to pick a threshold.

## 9. Smart sensors (distance, rotation, IMU)

Smart sensors use a port number (1 to 21), like motors. Check that each port is unused.

```cpp
inline pros::Distance distance(6);
```

| Sensor | Methods |
|---|---|
| **Distance** | `distance.get_distance()` returns millimeters (returns 9999 if nothing is detected) |
| **Rotation** | `get_angle()`, `get_position()` (in centidegrees), `reset_position()` |
| **IMU** | `get_heading()` (0 to 360), `get_rotation()` (continuous, can exceed 360) |

Examples:

```cpp
if (distance.get_distance() < 100) intake.move(0);      // stop when something is within 10 cm
```

For wall-based position resets with the distance sensor, see `correct_position()` in `sensor_loc.cpp`. Optical and vision sensors are covered in the Reference section at the end.

## 10. Adding controller methods

Put button logic in `controllerHub()`. It is called every loop from `opcontrol()`.

**1. Declare the function** in `Headers/controllerHub.hpp`. It should only declare:

```cpp
#pragma once
void controllerHub();
void runIntake();
void stopIntake();
```

**2. Define it** in `Definitions/controllerHub.cpp`:

```cpp
#include "Headers/controllerHub.hpp"
#include "Headers/globals.hpp"

bool pistonState = false;

void controllerHub() {
    if (master.get_digital(buttons::R1)) runIntake();
    else if (master.get_digital(buttons::R2)) intake.move(-127);   // reverse
    else stopIntake();

    // Toggle once per press
    if (master.get_digital_new_press(buttons::B)) {
        pistonState = !pistonState;
        piston.set_value(pistonState);
    }
}

void runIntake() { intake.move(127); }
void stopIntake() { intake.move(0); }
```

Controller methods:

| Method | Returns |
|---|---|
| `get_digital(btn)` | true the whole time the button is held |
| `get_digital_new_press(btn)` | true for one loop each time the button is pressed (use for toggles) |
| `get_analog(axis)` | -127 to 127 for a joystick axis |

Button and axis names are in the `buttons` namespace in `globals.hpp` (`R1`, `L2`, `A`, `UP`, `LY`, `RX`, and so on).

## 11. Logging

Both loggers are in `Definitions/logging.cpp` and started in `initialize()`.

| Function | Where the data goes |
|---|---|
| `logging()` | Terminal on your computer (USB) |
| `fileLogging()` | SD card in the brain (comment out its task if you don't use one) |

### Terminal logging

**End every print with `\n`.** The template's `logging()` has no newline, so lines run together and may not show up promptly.

```cpp
lemlib::Pose pose = chassis.getPose();
printf("x: %.2f, y: %.2f, theta: %.2f\n", pose.x, pose.y, pose.theta);
```

- View it with **PROS: Open Terminal**.
- **Plug USB straight into the brain.** Through the controller the output lags by several seconds.
- Keep the delay at 50 to 100 ms.

### SD card logging

`fileLogging()` writes the pose to `/usd/log.csv`. Use it when you can't stay plugged in, then open the file on a computer (Excel or Google Sheets).

- Insert the SD card **before** the program starts.
- Data is only saved on `fflush()`. The template flushes every 10 lines, so you lose at most about a second if power is cut.
- `"w"` overwrites the file each run. Use `"a"` to append.
- Change the header line from `"LOGGING"` to `"time_ms,x,y,theta"` so the columns are labeled.

---

## Include paths

If you get `No such file or directory` for a header, the include path doesn't match the folder layout. The simplest fix is to add this to the `Makefile`:

```make
EXTRA_CXXFLAGS=-Isrc
```

Then include headers from any folder as `#include "Headers/globals.hpp"` (exact capitalization). Run **PROS: Clean Project** after changing the Makefile.

If you see `multiple definition of ...`, something was defined in a header without `inline`. Headers should only contain declarations, `inline` objects, and `constexpr` values.

---

# Reference: Optical and Vision Sensors

Not needed for the basic setup. Come back to this when you add one of these sensors.

## Optical sensor

Detects color, brightness, and nearby objects. It has its own LED, so turn it on for consistent readings.

```cpp
inline pros::Optical colorSensor(12);   // smart port
```

| Method | Returns |
|---|---|
| `get_hue()` | color angle, 0 to 359 (red is near 0/360, green near 120, blue near 240) |
| `get_saturation()` | 0 to 1 (how vivid the color is) |
| `get_brightness()` | 0 to 1 |
| `get_proximity()` | 0 to 255 (higher means closer) |
| `get_rgb()` | struct with `red`, `green`, `blue` |
| `set_led_pwm(percent)` | LED brightness, 0 to 100 |

Color sorting example:

```cpp
colorSensor.set_led_pwm(100);

if (colorSensor.get_proximity() > 100) {            // something is in front of the sensor
    double hue = colorSensor.get_hue();
    bool isRed = (hue < 20 || hue > 340);
    bool isBlue = (hue > 200 && hue < 260);
    // react here, e.g. eject the wrong color
}
```

Tips:
- Print the hue for each game piece to find your own ranges. Lighting changes the numbers, so test under the lights you'll compete under.
- Mount it 0.5 to 1 inch from where the object passes, and shield it from ambient light if you can.
- Check `get_proximity()` first so you don't read the color of an empty background.

## Vision sensor

Detects objects by **color signature**. You teach it a color first, then it reports where objects of that color are in its view. (Vision sensor APIs differ between sensor versions and PROS releases, so check the PROS docs for your kernel if a method isn't recognized.)

```cpp
inline pros::Vision vision(14);   // smart port
```

**1. Create a signature.** Open the **VEX Vision Utility**, point the sensor at the object, and capture the color. The utility gives you the numbers for `signature_from_utility`:

```cpp
pros::vision_signature_s_t RED_SIG =
    pros::Vision::signature_from_utility(1, 8973, 11143, 10058, -2119, -1053, -1586, 5.4, 0);
vision.set_signature(1, &RED_SIG);   // slot 1
```

**2. Read objects.**

```cpp
pros::vision_object_s_t obj = vision.get_by_sig(0, 1);   // 0 = largest object, signature id 1

if (obj.signature != VISION_OBJECT_ERR_SIG) {            // an object was found
    int centerX = obj.x_middle_coord;   // horizontal position
    int width = obj.width;              // bigger means closer
}
```

| Field | Meaning |
|---|---|
| `x_middle_coord` | horizontal center of the object (0 to 315) |
| `y_middle_coord` | vertical center of the object (0 to 211) |
| `width`, `height` | size in pixels |
| `signature` | which signature matched |

The sensor's view is about 316 by 212 pixels, so the middle of the view is x = 158.

Aim at an object:

```cpp
pros::vision_object_s_t obj = vision.get_by_sig(0, 1);
if (obj.signature != VISION_OBJECT_ERR_SIG) {
    int error = obj.x_middle_coord - 158;     // positive means the object is to the right
    chassis.arcade(0, error * 0.5);           // turn toward it (tune the 0.5)
}
```

Tips:
- Re-capture the signature if the lighting changes.
- Use a smaller `range` value in `signature_from_utility` (the 5.4 above) if it picks up the wrong objects, and a larger one if it misses the right ones.
- Check `get_by_sig` results every loop and handle the "no object found" case, or the robot will chase stale data.
