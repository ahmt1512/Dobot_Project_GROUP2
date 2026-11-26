#pragma once
#include <Arduino.h>
#include <Dobot.h>

#define DEBUG 1

//This file mainly handles the variables, structs and enums used in the project.

const float contactHeight = -60.0; // suction makes contact with cube here
const float cubeHeight = 25.0f; // Cube's height
const int sensorPin = A0; 
const float JUMP_PARAMS[2] = {80.0f, 160.0f}; //the Z parameters for the setJumpParams() function.

// the drop levels for sensor calibration, it picks one of these values to drop the sensor reading from according to what value the current light level of the enviorment was giving.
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
  } // function to calculate the block height when placing a block into the bin, necessary to make the arm aim higher to stack the blocks.
  float getZRetrieve(){
    float zRetrieve = ((count - 1) * cubeHeight) + zcordbase;
    return zRetrieve;
  } // function to calculate the block height when retrieving. necessary to make the arm aim for the right place when retrieving.
}Depo;

typedef enum {
  IDLE = -1,
  LOOK_FOR_BLOCK = 0,
  STORE_BLOCK = 1,
  RETRIEVE_BLOCK = 2,
  BIN_FULL = 3
} STATUS; // registered states for the dobot arm

typedef enum {
  BLOCK1 = 0,
  BLOCK2 = 1,
  BLOCK3 = 2,
} BlockType; //types of block the arm can differentiate.

typedef enum {
  MOVING_TO_BAY = 0,
  MOVING_TO_BIN = 1,
  RELEASE_BLOCK = 2,
  MOVING_HOME = 3
} Moving_Status; //moving steps for the STORE_BLOCK stage.

typedef enum {
  ASK_FOR_BIN = 0,
  MOVE_TO_TARGET = 1,
  DROP_AT_BAY = 2,
  RETURN_HOME = 3
} Retrieving_status; //retrieving steps for the RETRIEVE_BLOCK stage.

// default positions for certain marks of interest.
const Pose homePose = {202.25f, 0.00f, -13.65f, 0.0f};
const Pose loadingBay = {264.98f, -156.45f, contactHeight, 0.0f};

// defined variables that will be used in later functions.
extern Dobot dobot;
extern int emptyBaseline;
extern int emptyThreshold;
extern int darkThreshold;
extern int lightThreshold;