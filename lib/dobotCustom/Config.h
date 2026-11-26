#pragma once
#include <Arduino.h>
#include <Dobot.h>

#define DEBUG 1

const float contactHeight = -60.0; // suction makes contact with cube here
const float cubeHeight = 25.0f; // Cube's height
const int sensorPin = A0;
const float JUMP_PARAMS[2] = {80.0f, 160.0f};

const int weakDrop = 100;
const int medDrop = 300;
const int strongDrop = 450;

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
  float rcord;
  int count;
  int max_capacity;
  float getZDrop(){
    float zDrop = (count * cubeHeight) + zcordbase;
    return zDrop;
  }
  float getZRetrieve(){
    float zRetrieve = ((count - 1) * cubeHeight) + zcordbase;
    return zRetrieve;
  }
}Depo;

typedef enum {
  IDLE = -1,
  LOOK_FOR_BLOCK = 0,
  STORE_BLOCK = 1,
  RETRIEVE_BLOCK = 2,
  BIN_FULL = 3
} STATUS;

typedef enum {
  BLOCK1 = 0,
  BLOCK2 = 1,
  BLOCK3 = 2,
} BlockType;

typedef enum {
  MOVING_TO_BAY = 0,
  MOVING_TO_BIN = 1,
  RELEASE_BLOCK = 2,
  MOVING_HOME = 3
} Moving_Status;

typedef enum {
  ASK_FOR_BIN = 0,
  MOVE_TO_TARGET = 1,
  DROP_AT_BAY = 2,
  RETURN_HOME = 3
} Retrieving_status;


const Pose homePose = {202.25f, 0.00f, -13.65f, 0.0f};
const Pose loadingBay = {264.98f, -156.45f, contactHeight, 0.0f};

extern Dobot dobot;
extern int emptyBaseline;
extern int emptyThreshold;
extern int darkThreshold;
extern int lightThreshold;