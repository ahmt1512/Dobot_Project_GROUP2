#include <Arduino.h>
#include "Dobot.h"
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


// put function declarations here:
void moveTo(float x, float y, float z, float r);
void grab(bool GRAB);

void setup() {
  dobot.begin();
}

void loop() {
  // put your main code here, to run repeatedly:
}

// put function definitions here:
void moveTo(float x, float y, float z, float r){
  uint8_t params[17];
  params[0] = 1;
  memcpy(&params[1], &x, 4);
  memcpy(&params[5], &y, 4);  
  memcpy(&params[9], &z, 4);
  memcpy(&params[13], &r, 4);

  uint8_t checkSum = 0;

  for(int i = 0; i < sizeof(params); i++){
    checkSum += params[i];
  }
  checkSum += 85;
  checkSum = -checkSum;

  uint8_t movingPosition[23] = {0xAA, 0xAA, 19, 84, 1};
  memcpy(&movingPosition[5], &params, 17);
  movingPosition[22] = checkSum;
  dobot.commandFrame(movingPosition);
}