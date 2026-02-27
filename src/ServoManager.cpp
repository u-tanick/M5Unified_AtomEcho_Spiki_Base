#include "ServoManager.h"

void ServoManager::setup() {
    myServo.setPeriodHertz(50); // Standard 50hz servo
    // FS90R Pulse Width Range: 700us - 2300us (Approx)
    // 90 = Stop, <90 = Rotate CW/CCW, >90 = Rotate CCW/CW
    myServo.attach(SERVO_PIN, 700, 2300); 
    myServo.write(90); // Stop
}

void ServoManager::startMotion() {
    servoActive = true;
    servoStartTime = millis();
    lastServoUpdate = 0; // すぐに動くようにトリガー
}

void ServoManager::setOnMotionEnded(std::function<void()> callback) {
    onMotionEnded = callback;
}

void ServoManager::stopMotion() {
    myServo.write(90); // Stop
    if (servoActive) {
        servoActive = false;
        if (onMotionEnded) {
            onMotionEnded();
        }
    }
}

bool ServoManager::isActive() {
    return servoActive;
}

void ServoManager::loop() {
    if (servoActive) {
        if (millis() - servoStartTime > SERVO_DURATION) {
            stopMotion();
        } else {
            if (millis() - lastServoUpdate > 1000) { // 1秒間隔で反転
                lastServoUpdate = millis();
                servoDirection = !servoDirection;
                myServo.write(servoDirection ? SERVO_SPEED_A : SERVO_SPEED_B);
            }
        }
    }
}
