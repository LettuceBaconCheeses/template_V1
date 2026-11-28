#ifndef GLOBALS
#define GLOBALS

/* ------------ INCLUDES ------------ */
#include "main.h"
#include <string>
#include <stdlib.h>
#include <iostream>
#include <sstream>
#include <string>
#include <cmath>

#include "lemlib/api.hpp"
#include "../Definitions/sensor_loc.cpp"

/* ------------ DEFINES ------------ */
inline std::string autonomousPath = " ";
inline std::string teamColor = " ";

// Constants
constexpr double PI = 3.141592;

// Controllers
inline pros::Controller master(pros::E_CONTROLLER_MASTER);
inline pros::Controller partner(pros::E_CONTROLLER_PARTNER);

/* ------------ GLOBAL VARIABLES ------------ */
// Defining button presses
namespace buttons {
    constexpr auto R1 = pros::E_CONTROLLER_DIGITAL_R1;
    constexpr auto R2 = pros::E_CONTROLLER_DIGITAL_R2;  
    constexpr auto L1 = pros::E_CONTROLLER_DIGITAL_L1;
    constexpr auto L2 = pros::E_CONTROLLER_DIGITAL_L2;

    constexpr auto A = pros::E_CONTROLLER_DIGITAL_A;
    constexpr auto B = pros::E_CONTROLLER_DIGITAL_B;
    constexpr auto X = pros::E_CONTROLLER_DIGITAL_X;
    constexpr auto Y = pros::E_CONTROLLER_DIGITAL_Y;

    constexpr auto UP = pros::E_CONTROLLER_DIGITAL_UP;
    constexpr auto DOWN = pros::E_CONTROLLER_DIGITAL_DOWN;
    constexpr auto LEFT = pros::E_CONTROLLER_DIGITAL_LEFT;
    constexpr auto RIGHT = pros::E_CONTROLLER_DIGITAL_RIGHT;

    constexpr auto LX = pros::E_CONTROLLER_ANALOG_LEFT_X;
    constexpr auto LY = pros::E_CONTROLLER_ANALOG_LEFT_Y;
    constexpr auto RX = pros::E_CONTROLLER_ANALOG_RIGHT_X;
    constexpr auto RY = pros::E_CONTROLLER_ANALOG_RIGHT_Y;
}

// MOTOR BREAKS
const pros::motor_brake_mode_e_t brake = pros::E_MOTOR_BRAKE_BRAKE;
const pros::motor_brake_mode_e_t coast = pros::E_MOTOR_BRAKE_COAST;
const pros::motor_brake_mode_e_t hold = pros::E_MOTOR_BRAKE_HOLD;

// ==============================================
/* ----------------- LEM LIB ----------------- */
// ==============================================

// MOTOR DEFINITIONS
inline pros::MotorGroup leftDrivetrain({1, 2}, pros::v5::MotorGears::blue);
inline pros::MotorGroup rightDrivetrain({3, 4}, pros::v5::MotorGears::blue);

// SUBSYSTEMS

// ODOMETRY
inline pros::Imu IMU(5);
inline pros::Distance distance(6);

inline pros::Rotation horizontalRotationSensor(7); // Left and right
inline pros::Rotation verticalRotationSensor(8); // Front and back

/* ------------ CHASSIS CONFIGURATION ------------ */

// Drivetrain
inline lemlib::Drivetrain drivetrain(&leftDrivetrain, // Left MotorGroup
                                    &rightDrivetrain, // Right MotorGroup
                                    12.5, // TrackWidth (Distance between the left wheel and the right wheel)
                                    lemlib::Omniwheel::NEW_275, // Size of the wheel
                                    600, // Drivetrain RPM
                                    2 // Horizontal drift (Default = 2)
); 

/* ------------ ODOMETRY CONFIGURATION ------------ */
                
// Tracking wheels
inline lemlib::TrackingWheel horizontalTrackingWheel(&horizontalRotationSensor, lemlib::Omniwheel::NEW_2, 0);
inline lemlib::TrackingWheel verticalTrackingWheel(&verticalRotationSensor, lemlib::Omniwheel::NEW_2, 0);

// Odometry settings
inline lemlib::OdomSensors sensors(&verticalTrackingWheel, // Vertical tracking wheel 1
                                    nullptr, // Vertical tracking wheel 2
                                    &horizontalTrackingWheel, // Horizontal tracking wheel 1
                                    nullptr, // Horizontal tracking wheel 2
                                    &IMU // Inertial Sensor
);

// ANGULAR PID
inline lemlib::ControllerSettings angularController(2,    // proportional gain (kP)                       * IMPORTANT
                                              0,    // integral gain (kI)                           * If needed
                                              10,   // derivative gain (kD)                         * IMPORTANT
                                              3,    // anti windup                                  * Optional       
                                              1,    // small error range, in degrees                
                                              100,  // small error range timeout, in milliseconds   
                                              3,    // large error range, in degrees                
                                              500,  // large error range timeout, in milliseconds
                                              0     // maximum acceleration (slew)                  * Safe to ignore
);
// LATERAL PID
inline lemlib::ControllerSettings lateralController(10,   // proportional gain (kP)                       * IMPORTANT
                                              0.3,    // integral gain (kI)                           * If Needed
                                              3,    // derivative gain (kD)                         * IMPORTANT         
                                              3,    // anti windup                                  * Optional
                                              1,    // small error range, in inches
                                              100,  // small error range timeout, in milliseconds
                                              3,    // large error range, in inches
                                              500,  // large error range timeout, in milliseconds
                                              20    // maximum acceleration (slew)                  * If robot slips or tips
);

// Initialize the Chassis
inline lemlib::Chassis chassis(drivetrain, 
                                lateralController,
                                angularController,
                                sensors

);

#endif