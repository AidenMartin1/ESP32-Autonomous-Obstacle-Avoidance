#include <ESP32Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ESP32 Autonomous Obstacle Detection and Avoidance System with OLED Monitoring
// Project: Programming for Robotics - Embedded System (Wokwi)

// ---------- OLED setup ----------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---------- HC-SR04 pins ----------
const int TRIG_PIN = 5;
const int ECHO_PIN = 18;

// ---------- Output pins ----------
const int GREEN_LED = 25;
const int YELLOW_LED = 26;
const int RED_LED = 27;
const int BUZZER_PIN = 14;
const int SERVO_PIN = 13;

// ---------- Distance thresholds in centimetres ----------
const int SAFE_DISTANCE = 50;
const int WARNING_DISTANCE = 25;
const int DANGER_DISTANCE = 10;

// ---------- Servo positions ----------
const int SERVO_CENTER = 90;
const int SERVO_SCAN = 120;
const int SERVO_AVOID = 45;
const int SERVO_EMERGENCY = 0;

// ---------- Behaviour states ----------
enum RobotState {
  SAFE_FORWARD,
  WARNING_SLOW,
  DANGER_STOP,
  EMERGENCY_REVERSE
};

RobotState currentState;
Servo steeringServo;

// ---------- Read distance from HC-SR04 ----------
long readDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  // If no echo is received, return a high distance
  if (duration == 0) {
    return 999;
  }

  long distance = duration * 0.034 / 2;
  return distance;
}

// ---------- Control LEDs, buzzer, and servo ----------
void setOutputs(bool green, bool yellow, bool red, bool buzzer, int servoAngle) {
  digitalWrite(GREEN_LED, green);
  digitalWrite(YELLOW_LED, yellow);
  digitalWrite(RED_LED, red);

  if (buzzer) {
    tone(BUZZER_PIN, 1000);
  } else {
    noTone(BUZZER_PIN);
  }

  steeringServo.write(servoAngle);
}

// ---------- Update OLED display ----------
void updateOLED(long distance, String stateText, String actionText) {
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("Obstacle Avoidance");

  display.setCursor(0, 16);
  display.print("Distance: ");
  display.print(distance);
  display.println(" cm");

  display.setCursor(0, 32);
  display.print("State: ");
  display.println(stateText);

  display.setCursor(0, 48);
  display.print("Action: ");
  display.println(actionText);

  display.display();
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  steeringServo.attach(SERVO_PIN);
  steeringServo.write(SERVO_CENTER);

  // Start I2C for OLED: SDA = GPIO 21, SCL = GPIO 22
  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED display not found");
  } else {
    display.setRotation(2);
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("System Starting...");
    display.display();
    delay(1000);
  }

  Serial.println("ESP32 Autonomous Obstacle Detection and Avoidance System Started");
}

void loop() {
  long distance = readDistanceCM();

  String stateText = "";
  String actionText = "";

  // ---------- Decide FSM state ----------
  if (distance > SAFE_DISTANCE) {
    currentState = SAFE_FORWARD;
  } 
  else if (distance > WARNING_DISTANCE) {
    currentState = WARNING_SLOW;
  } 
  else if (distance > DANGER_DISTANCE) {
    currentState = DANGER_STOP;
  } 
  else {
    currentState = EMERGENCY_REVERSE;
  }

  // ---------- Act based on FSM state ----------
  switch (currentState) {
    case SAFE_FORWARD:
      setOutputs(true, false, false, false, SERVO_CENTER);
      stateText = "SAFE";
      actionText = "Forward";

      Serial.print("Distance: ");
      Serial.print(distance);
      Serial.println(" cm | State: SAFE - Move Forward | Servo: Centre");
      break;

    case WARNING_SLOW:
      setOutputs(false, true, false, false, SERVO_SCAN);
      stateText = "WARNING";
      actionText = "Slow/Scan";

      Serial.print("Distance: ");
      Serial.print(distance);
      Serial.println(" cm | State: WARNING - Slow Down / Scan | Servo: Slight Turn");
      break;

    case DANGER_STOP:
      setOutputs(false, false, true, true, SERVO_AVOID);
      stateText = "DANGER";
      actionText = "Stop/Avoid";

      Serial.print("Distance: ");
      Serial.print(distance);
      Serial.println(" cm | State: DANGER - Stop / Avoid | Servo: Turn Away");
      break;

    case EMERGENCY_REVERSE:
      setOutputs(false, false, true, true, SERVO_EMERGENCY);
      stateText = "EMERGENCY";
      actionText = "Reverse";

      Serial.print("Distance: ");
      Serial.print(distance);
      Serial.println(" cm | State: EMERGENCY - Reverse / Avoid Collision | Servo: Hard Turn");
      break;
  }

  updateOLED(distance, stateText, actionText);

  delay(300);
}