#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

Servo radarServo;
Servo targetServo;

const int trigPin = 10;
const int echoPin = 11;
const int radarServoPin = 12;
const int buzzerPin = 8;
const int buttonPin = 7;
const int targetServoPin = 9;

long duration;
int distance;
int currentAngle = 0;
int lastDetectedAngle = 0;

LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Serial.begin(9600);
  radarServo.attach(radarServoPin);
  targetServo.attach(targetServoPin);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);  // Button active LOW

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Radar Activated");
  delay(1500);
  lcd.clear();
}

int getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 20000);
  if (duration == 0) return 400; // No echo: max range
  return duration * 0.034 / 2;
}

void loop() {
  // Sweep Left to Right
  for (int pos = 0; pos <= 180; pos++) {
    currentAngle = pos;
    radarServo.write(pos);
    delay(20);

    int d = getDistance();
    displayData(pos, d);

    // Within 50cm range — show on radar
    if (d <= 50) {
      lastDetectedAngle = pos; // Save angle of last detected object

      // Buzzer and Stop at <= 20cm
      if (d <= 20) {
        digitalWrite(buzzerPin, HIGH);
        lcd.setCursor(0, 1);
        lcd.print("ALERT: TOO CLOSE ");
        delay(500);
        digitalWrite(buzzerPin, LOW);
        stopServoUntilClear();
      }
    }

    // Check for button press
    if (digitalRead(buttonPin) == LOW) {
      alignTargetServo();
    }
  }

  // Sweep Right to Left
  for (int pos = 180; pos >= 0; pos--) {
    currentAngle = pos;
    radarServo.write(pos);
    delay(20);

    int d = getDistance();
    displayData(pos, d);

    if (d <= 50) {
      lastDetectedAngle = pos;

      if (d <= 20) {
        digitalWrite(buzzerPin, HIGH);
        lcd.setCursor(0, 1);
        lcd.print("ALERT: TOO CLOSE ");
        delay(500);
        digitalWrite(buzzerPin, LOW);
        stopServoUntilClear();
      }
    }

    if (digitalRead(buttonPin) == LOW) {
      alignTargetServo();
    }
  }
}

// Function to stop radar until object clears 20cm zone
void stopServoUntilClear() {
  while (true) {
    int d = getDistance();
    if (d > 20) break;
    delay(100);
  }
}

// Function to display angle and distance
void displayData(int angle, int dist) {
  Serial.print("Angle: ");
  Serial.print(angle);
  Serial.print("°  Distance: ");
  Serial.print(dist);
  Serial.println(" cm");

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Angle: ");
  lcd.print(angle);
  lcd.print("°");
  lcd.setCursor(0, 1);
  lcd.print("Dist: ");
  lcd.print(dist);
  lcd.print("cm");
}

// Function to align target servo with last detected angle
void alignTargetServo() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Targeting...");
  lcd.setCursor(0, 1);
  lcd.print("Angle: ");
  lcd.print(lastDetectedAngle);

  targetServo.write(lastDetectedAngle);
  Serial.print("Target Servo aligned at: ");
  Serial.println(lastDetectedAngle);

  delay(1000);
  lcd.clear();
}
