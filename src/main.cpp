#include <Arduino.h>
#include <Dobot.h>
#define DEBUG 1
Dobot dobot = Dobot();

const float contactHeight = 15.0f; // suction makes contact with cube here
const float cubeHeight = 25.0f; // Cube's height
float JUMP_PARAMS[2] = {45.0f, 120.0f};

typedef struct {
  float x;
  float y;
  float z;
  float r;
} Pose;

typedef struct {
  float xcord;
  float ycord;
  float zcordbase;
  float r;
  int count;
  int max_capacity;
  float getZDrop(){
    float zDrop = (count * cubeHeight) + zcordbase;
    return zDrop;
  }
}Depo;

typedef enum {
  IDLE = -1,
  LOOK_FOR_BLOCK = 0,
  RETRIEVE_BLOCK = 1,
  STORE_BLOCK = 2,
  BIN_FULL = 3
} STATUS;

typedef enum {
  BLOCK1 = 0,
  BLOCK2 = 1,
  BLOCK3 = 2,
} BlockType;

const Pose homePose = {180.0f, 0.0f, 40.0f, 0.0f};
const Pose loadingBay = {230.0f, 0.0f, contactHeight, 0.0f};
Depo bin1 = {180.0f, 150.0f, contactHeight, 0.0f, 0, 3};
Depo bin2 = {180.0f, -150.0f, contactHeight, 0.0f, 0, 3};
Depo bin3 = {100.0f, 190.0f, contactHeight, 0.0f, 0, 3};
STATUS currentState = IDLE;


// byte homing[] = {170, 170, 6, 31, 3, 0, 0, 0, 0, 222};

// put function declarations here:
void moveTo(float x, float y, float z, float r);
void setGrab(bool GRAB, bool isCtrl);
void setJumpParams(float jumpHeight, float heightLimit);

void setup() {
  dobot.begin();
  setJumpParams(JUMP_PARAMS[0], JUMP_PARAMS[1]);
  moveTo(homePose.x, homePose.y, homePose.z, homePose.r);
}

void loop() {
  /*
  char input = Serial.read();
  if(input == 'a'){
    dobot.printPose();
  } else if(input == 'b'){
    moveTo(250.0f, 0.0f, 50.0f, 0.0f);
  }
    */ // TESTING CODE
  switch (currentState){
    case(IDLE):
      if(Serial.read() == 'a'){
        currentState = LOOK_FOR_BLOCK;
      } // ADD A BETTER IDLE SYSTEM
      break;

    case(LOOK_FOR_BLOCK):
      break;

    case(RETRIEVE_BLOCK):
      break;

    case(STORE_BLOCK):
      break;

    case(BIN_FULL):
      break;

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
  DEBUG_PRINTLN("SetParams Working.");
}