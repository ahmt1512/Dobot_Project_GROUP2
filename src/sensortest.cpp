#include <Arduino.h>
const int sensorPin = A0;

void setup(){
    Serial.begin(115200);
    pinMode(sensorPin, INPUT);

    Serial.println("Photosensor test.");
}

void loop(){
    int sensorValue = analogRead(sensorPin);
    Serial.println(sensorValue);
    delay(1000);
}