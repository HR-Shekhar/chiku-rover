#include <Servo.h>

//==================================================
// PIN DEFINITIONS
//==================================================

// L298N
const int IN1 = 8;
const int IN2 = 9;
const int IN3 = 10;
const int IN4 = 11;

// Ultrasonic
const int TRIG_PIN = 4;
const int ECHO_PIN = 5;

// IR Sensors
const int LEFT_IR = 2;
const int RIGHT_IR = 3;

// Servo
const int SERVO_PIN = 6;

Servo head;

//==================================================
// CONSTANTS
//==================================================

const int SERVO_CENTER = 90;
const int SERVO_LEFT = 55;
const int SERVO_RIGHT = 125;

const int OBSTACLE_DISTANCE = 20; // cm

// Turning timings
// (We'll tune these later.)
const int TURN_TIME = 320;
const int REVERSE_TIME = 350;

//==================================================
// GLOBAL VARIABLES
//==================================================

int leftDistance = 0;
int rightDistance = 0;
int frontDistance = 0;

//==================================================
// SETUP
//==================================================

void setup()
{
    Serial.begin(9600);

    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);

    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);

    pinMode(LEFT_IR, INPUT);
    pinMode(RIGHT_IR, INPUT);

    head.attach(SERVO_PIN);

    stopMotors();

    bootAnimation();
}

//==================================================
// BOOT ANIMATION
//==================================================

void bootAnimation()
{
    head.write(SERVO_CENTER);
    delay(400);

    head.write(SERVO_LEFT);
    delay(500);

    head.write(SERVO_CENTER);
    delay(300);

    head.write(SERVO_RIGHT);
    delay(500);

    head.write(SERVO_CENTER);
    delay(500);
}

//==================================================
// MOTOR FUNCTIONS
//==================================================

void driveForward()
{
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);

    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
}

void driveBackward()
{
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);

    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
}

void stopMotors()
{
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);

    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
}

void rotateLeft()
{
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);

    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
}

void rotateRight()
{
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);

    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
}

//==================================================
// BASIC MOVEMENTS
//==================================================

void reverseRobot()
{
    driveBackward();
    delay(REVERSE_TIME);

    stopMotors();
}

void turnLeftTimed()
{
    rotateLeft();
    delay(TURN_TIME);

    stopMotors();
}

void turnRightTimed()
{
    rotateRight();
    delay(TURN_TIME);

    stopMotors();
}

//==================================================
// ULTRASONIC
//==================================================

int measureDistance()
{
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);

    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);

    digitalWrite(TRIG_PIN, LOW);

    long duration = pulseIn(ECHO_PIN, HIGH, 30000);

    if (duration == 0)
        return 400;

    int distance = duration * 0.0343 / 2;

    return distance;
}

//==================================================
// IR SENSOR FUNCTIONS
//==================================================

bool leftEdge()
{
    return digitalRead(LEFT_IR);
}

bool rightEdge()
{
    return digitalRead(RIGHT_IR);
}

//==================================================
// SERVO FUNCTIONS
//==================================================

void headCenter()
{
    head.write(SERVO_CENTER);
    delay(250);
}

void headTiltLeft()
{
    head.write(SERVO_LEFT);
    delay(250);
}

void headTiltRight()
{
    head.write(SERVO_RIGHT);
    delay(250);
}

void curiousAnimation()
{
    headTiltLeft();

    headCenter();

    headTiltRight();

    headCenter();
}

//==================================================
// EDGE AVOIDANCE
//==================================================

void avoidEdge()
{
    stopMotors();

    reverseRobot();

    if (leftEdge() && !rightEdge())
    {
        turnRightTimed();
    }
    else if (rightEdge() && !leftEdge())
    {
        turnLeftTimed();
    }
    else
    {
        // Both sensors detected edge
        turnRightTimed();
        turnRightTimed();
    }
}

//==================================================
// SCAN LEFT
//==================================================

int scanLeft()
{
    rotateLeft();
    delay(TURN_TIME);

    stopMotors();
    delay(200);

    curiousAnimation();

    int d = measureDistance();

    Serial.print("Left Distance: ");
    Serial.println(d);

    return d;
}

//==================================================
// SCAN FRONT
//==================================================

int scanFront()
{
    delay(200);

    int d = measureDistance();

    Serial.print("Front Distance: ");
    Serial.println(d);

    return d;
}

//==================================================
// SCAN RIGHT
//==================================================

int scanRight()
{
    // From left position to right position
    rotateRight();
    delay(TURN_TIME * 2);

    stopMotors();
    delay(200);

    curiousAnimation();

    int d = measureDistance();

    Serial.print("Right Distance: ");
    Serial.println(d);

    return d;
}

//==================================================
// RETURN TO CENTER
//==================================================

void returnCenter()
{
    rotateLeft();
    delay(TURN_TIME);

    stopMotors();
}

//==================================================
// DECIDE BEST PATH
//==================================================

void chooseBestDirection()
{
    leftDistance = scanLeft();

    frontDistance = scanFront();

    rightDistance = scanRight();

    returnCenter();

    Serial.println("----------------------");

    Serial.print("L : ");
    Serial.println(leftDistance);

    Serial.print("F : ");
    Serial.println(frontDistance);

    Serial.print("R : ");
    Serial.println(rightDistance);

    Serial.println("----------------------");

    // Front is best
    if(frontDistance >= leftDistance &&
       frontDistance >= rightDistance)
    {
        Serial.println("Going Forward");
        return;
    }

    // Left is best
    if(leftDistance > rightDistance)
    {
        Serial.println("Turning Left");

        turnLeftTimed();

        return;
    }

    // Right is best
    Serial.println("Turning Right");

    turnRightTimed();
}

//==================================================
// OBSTACLE HANDLER
//==================================================

void checkObstacle()
{
    int distance = measureDistance();

    Serial.print("Distance : ");
    Serial.println(distance);

    if(distance <= OBSTACLE_DISTANCE)
    {
        stopMotors();

        delay(200);

        curiousAnimation();

        chooseBestDirection();
    }
}

//==================================================
// MAIN LOOP
//==================================================

void loop()
{
    //------------------------------------------------
    // 1. EDGE DETECTION (Highest Priority)
    //------------------------------------------------

    if(leftEdge() || rightEdge())
    {
        Serial.println("EDGE DETECTED");

        avoidEdge();

        return;
    }

    //------------------------------------------------
    // 2. OBSTACLE DETECTION
    //------------------------------------------------

    checkObstacle();

    //------------------------------------------------
    // 3. NORMAL DRIVING
    //------------------------------------------------

    driveForward();
}