#include <Arduino.h>
const int sensorPin = A0;

void setup(){
    Serial.begin(115200);
    pinMode(sensorPin, INPUT);

    Serial.println("Photosensor test.");
}

void loop(){
    long sum = 0;
    for(int i = 0; i < 16; i++){
    sum += analogRead(sensorPin);
    }
    sum /= 16;
    Serial.println(sum);
    delay(1000);
}