#pragma once
#include <Arduino.h>
#include <ESP32Servo.h>
#include <functional>

class ServoManager {
public:
    void setup();
    void loop();
    void startMotion();
    void stopMotion();
    bool isActive();
    void setOnMotionEnded(std::function<void()> callback);

private:
    Servo myServo;
    bool servoActive = false;
    unsigned long servoStartTime = 0;
    unsigned long lastServoUpdate = 0;
    int servoDirection = 0;
    std::function<void()> onMotionEnded;

    static const int SERVO_PIN = 26; // Grove Port (Yellow Wire)
    static const unsigned long SERVO_DURATION = 3000;
    static const int SERVO_SPEED_A = 75;   // 方向A (0~89)
    static const int SERVO_SPEED_B = 105; // 方向B (91~180)
};
