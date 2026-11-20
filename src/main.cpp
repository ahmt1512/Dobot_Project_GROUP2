#include <Arduino.h>
#include <Dobot.h>
#define DEBUG 1
Dobot dobot = Dobot();

typedef struct {
  float x;
  float y;
  float z;
  float r;
} Pose;

typedef enum {
  IDLE = -1,
  LOOK_FOR_BLOCK = 0,
  RETRIEVE_BLOCK = 1,
  STORE_BLOCK = 2
} STATUS;

typedef enum {
  BLOCK1 = 0,
  BLOCK2 = 1,
  BLOCK3 = 2,
} BlockType;

const Pose homePose = {0, 0, 0, 0};
const Pose loadingBay = {0, 0, 0, 0};
const Pose unLoadingBays[3] ={
  {0, 0, 0, 0},
  {0, 0, 0, 0},
  {0, 0, 0, 0}
};

// byte homing[] = {170, 170, 6, 31, 3, 0, 0, 0, 0, 222};

// put function declarations here:
void moveTo(float x, float y, float z, float r);
void setGrab(bool GRAB, bool isCtrl);
void setJumpParams(float jumpHeight, float heightLimit);

void setup() {
  dobot.begin();
}

void loop() {
  char input = Serial.read();
  if(input == 'a'){
    dobot.printPose();
  } else if(input == 'b'){
    moveTo(250.0f, 0.0f, 50.0f, 0.0f);
  }
}

// put function definitions here:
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
 DEBUG_PRINTLN("moveTo working.");
}

void setGrab(bool GRAB, bool isCtrl){
  uint8_t params[2] = {isCtrl, GRAB};
  uint8_t checkSum = 62 + 3 + params[0] + params[1];
  checkSum = -checkSum;
  uint8_t command[8] = {0xAA, 0xAA, 4, 62, 3, params[0], params[1], checkSum};
  dobot.commandFrame(command);
  DEBUG_PRINTLN("setGrab working.");
}

void setJumpParams(float jumpHeight, float heightLimit){
  uint8_t params[8] = {0};
  memcpy(&params, &jumpHeight, 4);
  memcpy(&params, &heightLimit, 4);
  uint8_t checkSum = 82 + 3;
  uint8_t command[14] = {0xAA, 0xAA, 10, 82, 3};
  for(int i = 0; i < sizeof(params); i++){
    command[i+5] = params[i];
    checkSum += params[i];
  }
  command[13] = -checkSum;
  dobot.commandFrame(command);
}