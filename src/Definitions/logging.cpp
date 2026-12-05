#include "../Headers/globals.hpp"

void logging() {
    while (true) {
        lemlib::Pose pose = chassis.getPose();
        printf("x: %.2f, y: %.2f, Theta: %.2f", pose.x, pose.y, pose.theta);

        pros::delay(50);
    }
}

void fileLogging() {
    
}