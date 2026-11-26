#include <Arduino.h>
#include <Dobot.h>
#include "dobotFunctions.h"
#include "Config.h"

void moveTo(float x, float y, float z, float r){

 uint8_t params[17] = {0};
 params[0] = 0;
 memcpy(&params[1], &x, 4);
 memcpy(&params[5], &y, 4);
 memcpy(&params[9], &z, 4);
 memcpy(&params[13], &r, 4);
 uint8_t checkSum = 0;

 for(int i = 0; i < sizeof(params); i++){
  checkSum += params[i];
 }
 
 checkSum += 87;
 checkSum = -checkSum;

 uint8_t movingPosition[23] = {0xAA, 0xAA, 19, 84, 3};
 memcpy(&movingPosition[5], &params, 17);
 memcpy(&movingPosition[22], &checkSum, 1);


 // uint8_t movehere[] = {0xAA, 0xAA, 19, 84, 3, params[0], params[1], params[2], params[3], params[4], 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 236};
 dobot.commandFrame(movingPosition);
 delay(200);
 DEBUG_PRINTLN("moveTo working.");
}

void setGrab(bool GRAB, bool isCtrl){
  uint8_t params[2] = {isCtrl, GRAB};
  uint8_t checkSum = 62 + 3 + params[0] + params[1];
  checkSum = -checkSum;
  uint8_t command[8] = {0xAA, 0xAA, 4, 62, 3, params[0], params[1], checkSum};
  dobot.commandFrame(command);
  delay(200);
  DEBUG_PRINTLN("setGrab working.");
}

void setJumpParams(float jumpHeight, float heightLimit){
  uint8_t params[8] = {0};
  memcpy(&params[0], &jumpHeight, 4);
  memcpy(&params[4], &heightLimit, 4);
  uint8_t checkSum = 82 + 3;
  uint8_t command[14] = {0xAA, 0xAA, 10, 82, 3};
  for(int i = 0; i < sizeof(params); i++){
    command[i+5] = params[i];
    checkSum += params[i];
  }
  command[13] = -checkSum;
  dobot.commandFrame(command);
  delay(200);
  DEBUG_PRINTLN("SetParams Working.");
}

int readFilteredSensor(){
  int sum = 0;
  for(int i = 0; i < 16; i++){
    sum += analogRead(sensorPin);
  }
  sum /= 16;
  return sum;
}

void calibrateBaseline(){
  delay(200);
  long whole = 0;
  const int Pass = 10;

  for(int i = 0; i < Pass; i++){
    whole += readFilteredSensor();
    delay(50);
  }

  emptyBaseline = whole / Pass;
  emptyThreshold = emptyBaseline - weakDrop;
  darkThreshold = emptyBaseline - medDrop;
  lightThreshold = emptyBaseline - strongDrop;
}

void calibrateHome(){
  uint8_t homingCmd[10] = {0xAA, 0xAA, 6, 31, 3, 0, 0, 0, 0, 222};
  dobot.commandFrame(homingCmd);
  delay(20000);
}