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

## 9. Smart sensors (distance, optical, and more)

Smart sensors use a port number (1 to 21), like motors. Check that each port is unused.

```cpp
inline pros::Distance distance(6);
inline pros::Optical colorSensor(12);
```

| Sensor | Methods |
|---|---|
| **Distance** | `distance.get_distance()` returns millimeters (returns 9999 if nothing is detected) |
| **Optical** | `get_hue()` (0 to 359), `get_proximity()` (0 to 255), `set_led_pwm(100)` to turn on its LED |
| **Rotation** | `get_angle()`, `get_position()` (in centidegrees), `reset_position()` |
| **IMU** | `get_heading()` (0 to 360), `get_rotation()` (continuous, can exceed 360) |

Examples:

```cpp
if (distance.get_distance() < 100) intake.move(0);      // stop when something is within 10 cm

colorSensor.set_led_pwm(100);
bool isRed = colorSensor.get_hue() < 20 || colorSensor.get_hue() > 340;
```

For wall-based position resets with the distance sensor, see `correct_position()` in `sensor_loc.cpp`.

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

**Check the `buttons` namespace.** In the template, `buttons::L2` is mapped to `E_CONTROLLER_DIGITAL_R2`. It should be `E_CONTROLLER_DIGITAL_L2`.

## 11. Logging

The template has two logging functions in `Definitions/logging.cpp`, declared in `Headers/logging.hpp`.

| Function | Where the data goes | Started in `initialize()`? |
|---|---|---|
| `logging()` | Terminal on your computer (USB) | Yes |
| `fileLogging()` | SD card in the brain | No, it's empty for now |

### Terminal logging (`logging()`)

`logging()` runs as a background task and prints the robot's pose. **End every print with `\n`.** The template's version has no newline, so lines run together and the terminal may not show them promptly.

```cpp
void logging() {
    while (true) {
        lemlib::Pose pose = chassis.getPose();
        printf("x: %.2f, y: %.2f, theta: %.2f\n", pose.x, pose.y, pose.theta);
        pros::delay(100);
    }
}
```

- View it with **PROS: Open Terminal**.
- **Plug USB straight into the brain.** Through the controller the output lags by several seconds.
- Keep the delay at 50 to 100 ms, and keep lines short. Printing too fast backs up the output.
- Calling `getPose()` once and printing from the saved value keeps X, Y, and theta from the same moment.

You can log anything else the same way, like `distance.get_distance()` or a motor's `get_actual_velocity()`.

### SD card logging (`fileLogging()`)

Use this when you can't stay plugged into USB, such as during a driver run or an auton at the field. The brain writes to a file on the SD card, and you read it on a computer afterward.

```cpp
void fileLogging() {
    if (!pros::usd::is_installed()) return;          // no SD card, so do nothing

    FILE* file = fopen("/usd/log.csv", "w");         // "w" overwrites, "a" appends
    if (file == nullptr) return;

    fprintf(file, "time_ms,x,y,theta\n");            // header row
    int lines = 0;

    while (true) {
        lemlib::Pose pose = chassis.getPose();
        fprintf(file, "%lu,%.2f,%.2f,%.2f\n",
                (unsigned long)pros::millis(), pose.x, pose.y, pose.theta);

        if (++lines % 10 == 0) fflush(file);         // save to the card about once per second
        pros::delay(100);
    }
}
```

Start it in `initialize()` next to the terminal logger:

```cpp
pros::Task loggingTask(logging);
pros::Task fileLoggingTask(fileLogging);
```

Things to know:

- **Insert the SD card before the program starts.** Don't rely on hot-plugging it.
- **Data is only guaranteed on the card after `fflush()` or `fclose()`.** If you pull power without flushing, you lose the recent lines. The `fflush` every 10 lines above limits the loss to about a second.
- **`"w"` overwrites** the old file each run. Use `"a"` to append, or use a different file name per run so you don't lose earlier logs.
- **Paths start with `/usd/`.** Keep file names short and simple.
- **Read it** by removing the SD card and opening `log.csv` on a computer. It opens in Excel or Google Sheets, where you can graph X/Y or compare it against what the robot actually did.
- Writing the file is slower than printing, so 100 ms or slower is a good rate.

### Logging tips

- Log during a tuning run, then check where the robot actually ended up. If the log says the robot reached (0, 24) but a tape measure says otherwise, the problem is odometry, not PID.
- `pros::lcd::initialize()` and `pros::lcd::print` conflict with the touchscreen auton selector. Use the terminal or SD card for debug output instead.

---

## Include paths

If you get `No such file or directory` for a header, the include path doesn't match the folder layout. The simplest fix is to add this to the `Makefile`:

```make
EXTRA_CXXFLAGS=-Isrc
```

Then include headers from any folder as `#include "Headers/globals.hpp"` (exact capitalization). Run **PROS: Clean Project** after changing the Makefile.

If you see `multiple definition of ...`, something was defined in a header without `inline`. Headers should only contain declarations, `inline` objects, and `constexpr` values.
