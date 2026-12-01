#include <Arduino.h>
#include <Dobot.h>
#include "dobotFunctions.h"
#include "Config.h"

// the function that changes the coordinants of the dobot arm according to x,y,z and r inputs.
void moveTo(float x, float y, float z, float r){

 /*
 makes a parameter consisting of 17 bits, the first bit makes the arm move in XYZ_JUMP mode,
 which makes the arm move upward before changing coordinants, so that it does not collide with
 any other blocks. the next bits are the bit values of the inputted floats, which tell the arm what
 coordinants to move to.
 */ 
 uint8_t params[17] = {0};
 params[0] = 0;
 memcpy(&params[1], &x, 4);
 memcpy(&params[5], &y, 4);
 memcpy(&params[9], &z, 4);
 memcpy(&params[13], &r, 4);
 uint8_t checkSum = 0;

 // adds up all params values for a checksum calculation that will happen later,
 // since the data type is uint8_t it will automatically role over at the value 256 and no extra math needs to be done.
 for(int i = 0; i < sizeof(params); i++){
  checkSum += params[i];
 }
 
 // adds another 87,
 // since these bits would not change between different inputs no extra logic needed to be determined.
 checkSum += 87;
 // sets checksum to its negative version so it rolls over for the actual needed value.
 // It rolls over because the data type uint8_t cannot store negative values.
 checkSum = -checkSum;

 // adds the predetermined bits to the full data packet.
 uint8_t movingPosition[23] = {0xAA, 0xAA, 19, 84, 3};
 memcpy(&movingPosition[5], &params, 17);
 memcpy(&movingPosition[22], &checkSum, 1);


 // sends the datapacket to the dobot arm so that it moves.
 dobot.commandFrame(movingPosition);
 delay(200);
 DEBUG_PRINTLN("moveTo working.");
}

// the function that handles the logic of grabbing and releasing with the suction cup.
void setGrab(bool GRAB, bool isCtrl){
  // sets a parameter of 2 for the grabbing function. calculates the checksum by adding them up and rolling over the checksum again.
  uint8_t params[2] = {isCtrl, GRAB};
  uint8_t checkSum = 62 + 3 + params[0] + params[1];
  checkSum = -checkSum;
  // sets up the parameter that will be sent as the data packet.
  uint8_t command[8] = {0xAA, 0xAA, 4, 62, 3, params[0], params[1], checkSum};
  dobot.commandFrame(command);
  delay(200);
  DEBUG_PRINTLN("setGrab working.");
}

// the function that sets up the values for the XYZ_jump mode, it controls how high it will jump up when moving.
void setJumpParams(float jumpHeight, float heightLimit){
  // sets up a parameter for all the necessary bits involeved for the data packet, and calculates the checksum.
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

// the function that grabs the values from the sensor, and runs it through an averaging filter with a window size of 16.
int readFilteredSensor(){
  int sum = 0;
  for(int i = 0; i < 16; i++){
    sum += analogRead(sensorPin);
  }
  sum /= 16;
  return sum;
}

// calibrates the sensor, it measures the first 160 samples and determines what light range the current enviorment is set at. adjusts its expected values according to it.
void calibrateBaseline(){
  delay(200);
  long whole = 0;
  const int Pass = 10;

  // measures 160 samples.
  for(int i = 0; i < Pass; i++){
    whole += readFilteredSensor();
    delay(50);
  }

  /* calculates the variables for the different enviorments that it could be in.
    the empty baseline is the baseline for when the sensor has nothing infront of it.
    which is why is it very important that when the code initially runs the front of the sensor is empty. 
  */
  emptyBaseline = whole / Pass;
  emptyThreshold = emptyBaseline - weakDrop;
  darkThreshold = emptyBaseline - medDrop;
  lightThreshold = emptyBaseline - strongDrop;
}


// calibrates the sensors XYZ coordinant system to no drift occours between different runs of the code.
void calibrateHome(){
  uint8_t homingCmd[10] = {0xAA, 0xAA, 6, 31, 3, 0, 0, 0, 0, 222};
  dobot.commandFrame(homingCmd);
  delay(20000);
}