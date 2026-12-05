#include "../Headers/globals.hpp"

void logging() {
    while (true) {
        lemlib::Pose pose = chassis.getPose();
        printf("x: %.2f, y: %.2f, Theta: %.2f", pose.x, pose.y, pose.theta);

        pros::delay(50);
    }
}

void fileLogging() {
    if (!pros::usd::is_installed()) return;

    FILE* file = fopen("/usd/log.csv", "w");
    if (file == nullptr) return;

    fprintf(file, "LOGGING\n");

    int lines = 0;
    while (true) {
        lemlib::Pose pose = chassis.getPose();
        fprintf(file, "%lu,%.2f,%.2f,%.2f\n",
                (unsigned long)pros::millis(), pose.x, pose.y, pose.theta);

        if (++lines % 10 == 0) fflush(file);         
        pros::delay(100);
    }
}