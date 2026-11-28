# PROS + LemLib Template

Most configuration is in `src/Headers/globals.hpp`. Driver code goes in `src/main.cpp` and `src/Definitions/controllerHub.cpp`.

## TL;DR

1. **Ports:** set your motor, IMU, and rotation sensor ports in `globals.hpp`. A negative port reverses the device.
2. **Drivetrain:** set track width, wheel size, and wheel RPM.
3. **Drive code:** add `chassis.arcade(...)` to `opcontrol()`.
4. **Tracking wheels:** set the wheel size and measure the offset from the robot's center.
5. **Test odometry** by pushing the robot by hand and watching the pose. Fix directions with a minus sign on the port.
6. **Tune PID** (`lateralController` and `angularController`). Change one value at a time.
7. **Add mechanisms:** define motors and ADI devices in `globals.hpp`, add controls in `controllerHub.cpp`.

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

Print the pose in a task (see the `logging()` function in `main.cpp`):

```cpp
lemlib::Pose pose = chassis.getPose();
printf("X: %.2f  Y: %.2f  Theta: %.2f\n", pose.x, pose.y, pose.theta);
```

Plug USB into the **brain** (not the controller), or the output will lag by seconds.

**Push the robot by hand** (motors idle):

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

## 7. Adding motors and ADI devices

Define every device in `globals.hpp` as `inline`, then use it from any file that includes `globals.hpp`.

```cpp
// Motors
inline pros::Motor intake(9, pros::v5::MotorGears::green);       // negative port = reversed
inline pros::MotorGroup lift({10, -11}, pros::v5::MotorGears::red);

// ADI (three-wire) devices use a letter, A to H
inline pros::adi::DigitalOut clamp('A');          // pneumatic piston
inline pros::adi::DigitalIn limitSwitch('B');     // limit switch

// Smart sensors use a port number
inline pros::Optical colorSensor(12);
inline pros::Distance distanceSensor(13);
```

Using them:

```cpp
intake.move(127);              // -127 to 127
intake.move(0);
clamp.set_value(true);         // extend or retract the piston
bool pressed = limitSwitch.get_value();
```

Place new devices above the `chassis` object, and don't reuse a port that is already taken.

## 8. Adding controller methods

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

bool clampState = false;

void controllerHub() {
    if (master.get_digital(buttons::R1)) runIntake();
    else if (master.get_digital(buttons::R2)) intake.move(-127);   // reverse
    else stopIntake();

    // Toggle once per press
    if (master.get_digital_new_press(buttons::B)) {
        clampState = !clampState;
        clamp.set_value(clampState);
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

**Check the `buttons` namespace.** In the template, `buttons::L2` is mapped to `E_CONTROLLER_DIGITAL_R2`. It should be `E_CONTROLLER_DIGITAL_L2`.

---

## Include paths

If you get `No such file or directory` for a header, the include path doesn't match the folder layout. The simplest fix is to add this to the `Makefile`:

```make
EXTRA_CXXFLAGS=-Isrc
```

Then include headers from any folder as `#include "Headers/globals.hpp"` (exact capitalization). Run **PROS: Clean Project** after changing the Makefile.

If you see `multiple definition of ...`, something was defined in a header without `inline`. Headers should only contain declarations, `inline` objects, and `constexpr` values.
