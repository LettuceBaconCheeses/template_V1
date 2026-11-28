#include "main.h"

// INCLUDES
#include "Headers/globals.hpp"
#include "Headers/autonPaths.hpp"
#include "Headers/controllerHub.hpp"
#include "Headers/AutonSelector.hpp"

AutonSelector autonSelector;

// Logging for the terminal
void logging() {
	while (true) {
		pros::delay(50);
	}
}

void initialize() {
	pros::lcd::initialize();
	chassis.calibrate();
	pros::Task loggingTask(logging);


	// INITIALIZING UI AND AUTONOMOUS
	pros::screen::erase();
	pros::delay(1000);
	autonSelector.setAutons(std::vector<autonomousRoute>{
		autonomousRoute{"red", "Red Auton 1", "1st Red Auton", redAuton1},
        autonomousRoute{"red", "Red Auton 2", "2nd Red Auton", redAuton2},
        autonomousRoute{"blue", "Blue Auton 1", "1st Blue Auton", blueAuton1},
        autonomousRoute{"blue", "Blue Auton 2", "2nd Blue Auton", blueAuton2}
	});
	autonSelector.setSkillsAuton(autonomousRoute{"red", "Skills", "Skills Auton", skillsAuton});
	autonSelector.start();
}

void disabled() {}
void competition_initialize() {}

void autonomous() {
	autonSelector.runAuton();
}

void opcontrol() {
	while (true) {
		// ONLY FOR TESTING, up to run AUTONOMOUS
		if (!pros::competition::is_connected() && master.get_digital_new_press(buttons::UP))  autonomous();

		controllerHub();

		pros::delay(20);
	}
}