#include <Arduino.h>
#include <Servo.h>

constexpr uint8_t SERVO_PIN = 18;
constexpr uint8_t POT_PIN = 4;

constexpr uint16_t POT_MAX_ANGLE = 300; // maximum angle for the potentiometer
constexpr uint16_t SERVO_MAX_ANGLE = 180;

Servo myServo;

void setup() {
    Serial0.begin(115200);

    analogReadResolution(12); // analogRead(): 0–4095
    myServo.attach(SERVO_PIN);
}

void loop() {
  
  const int potValue = analogRead(POT_PIN);
  const int pot_angle = map(potValue, 0, 4095, 0, POT_MAX_ANGLE);

  if(pot_angle > SERVO_MAX_ANGLE) {
  
    Serial0.printf("Servo deviation: %d degrees\n", pot_angle);
  } 
  else {
  
    myServo.write(pot_angle);
  }

  delay(20);
}