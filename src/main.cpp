#include <Arduino.h>
#include <Dobot.h>
#define DEBUG 1
Dobot dobot = Dobot();

const float contactHeight = 15.0f; // suction makes contact with cube here
const float cubeHeight = 25.0f; // Cube's height
const int sensorPin = A0;
float JUMP_PARAMS[2] = {45.0f, 120.0f};
int emptyBaseline = 1000;
int emptyThreshold = 920;
int darkThreshold = 720;
int lightThreshold = 520;
int weakDrop = 100;
int medDrop = 300;
int strongDrop = 450;
bool idlePromt = false;
bool retrievePrompt = false;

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

const Pose homePose = {180.0f, 0.0f, 40.0f, 0.0f};
const Pose loadingBay = {230.0f, 0.0f, contactHeight, 0.0f};
Depo bin1 = {180.0f, 150.0f, contactHeight, 0.0f, 0, 3};
Depo bin2 = {180.0f, -150.0f, contactHeight, 0.0f, 0, 3};
Depo bin3 = {100.0f, 190.0f, contactHeight, 0.0f, 0, 3};
BlockType currentBlock = BLOCK1;
Moving_Status Storing = MOVING_TO_BAY;
Retrieving_status Retrieving = ASK_FOR_BIN;
STATUS currentState = IDLE;
Depo* targetBin;
bool blockSeen = false;
unsigned long currentTime = 0;


// byte homing[] = {170, 170, 6, 31, 3, 0, 0, 0, 0, 222};

// put function declarations here:
void moveTo(float x, float y, float z, float r);
void setGrab(bool GRAB, bool isCtrl);
void setJumpParams(float jumpHeight, float heightLimit);
int readFilteredSensor();
void calibrateBaseline();

void setup() {
  dobot.begin();
  setJumpParams(JUMP_PARAMS[0], JUMP_PARAMS[1]);
  moveTo(homePose.x, homePose.y, homePose.z, homePose.r);
  pinMode(sensorPin, INPUT);
  calibrateBaseline();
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
    case(IDLE):{
      if(!idlePromt){
        Serial.println("Enter 's' to store, 'r' to retrieve:");
        idlePromt = true;
        currentTime = millis();
      }

      if(millis() - currentTime >= 2000){
        Serial.println("Please enter a prompt.");
        currentTime = millis();
      }

      if(Serial.available() > 0){
        char modeDec = Serial.read();
        if(modeDec == '\n' || modeDec == '\r') break;

        if(modeDec == 's'){
          Serial.println("Mode: Store.");
          currentState = LOOK_FOR_BLOCK;
          idlePromt = false;
        } else if(modeDec == 'r'){
          Serial.println("Mode: Retrieve.");
          currentState = RETRIEVE_BLOCK;
          idlePromt = false;
        } else{
          Serial.println("Please enter a valid input.");
        }
      }
      break;
    }
    case(LOOK_FOR_BLOCK):{
      if(readFilteredSensor() < emptyThreshold){
        if(!blockSeen){
          blockSeen = true;
          currentTime = millis();
        } else if (millis() - currentTime >= 250){
          int chosenReading = readFilteredSensor();
          blockSeen = false;

          if(chosenReading > darkThreshold){
            currentBlock = BLOCK3;
            targetBin = &bin3;
            DEBUG_PRINTLN("DARK BLOCK SEEN");
          } else if (chosenReading > lightThreshold){
            currentBlock = BLOCK2;
            targetBin = &bin2;
            DEBUG_PRINTLN("MEDIUM BLOCK SEEN");
          } else{
            currentBlock = BLOCK1;
            targetBin = &bin1;
            DEBUG_PRINTLN("LIGHT BLOCK SEEN");
          }

          if(targetBin->count < targetBin->max_capacity){
            currentState = STORE_BLOCK;
          } else{
            currentState = BIN_FULL;
          }
        }
      } else {
        blockSeen = false;
      }
      break;
    }

    case(STORE_BLOCK):{
      switch(Storing){
        case(MOVING_TO_BAY):{
          moveTo(loadingBay.x, loadingBay.y, loadingBay.z, loadingBay.r);
          setGrab(true, true);
          currentTime = millis();
          Storing = MOVING_TO_BIN;
          break;
        }

        case(MOVING_TO_BIN):{
          if(millis() - currentTime >= 2000){
            moveTo(targetBin->xcord, targetBin->ycord, targetBin->getZDrop(), targetBin->rcord);
            currentTime = millis();
            Storing = RELEASE_BLOCK;
          }
          break;
        }

        case(RELEASE_BLOCK):{
          if(millis() - currentTime >= 2000){
            setGrab(false, true);
            targetBin->count++;
            moveTo(homePose.x, homePose.y, homePose.z, homePose.r);
            currentTime = millis();
            Storing = MOVING_HOME;
          }
          break;
        }

        case(MOVING_HOME):{
          if(millis() - currentTime >= 1000){
            Storing = MOVING_TO_BAY;
            currentState = IDLE;
          }
          break;
        }

      }

      break;

    }

    case(RETRIEVE_BLOCK):{
      switch(Retrieving){
        case(ASK_FOR_BIN):{
          if(!retrievePrompt){
            Serial.println("Please pick from bins 1, 2 and 3. Or to cancel, press c.");
            retrievePrompt = true;
          }

          if(Serial.available() > 0){
            char choice = Serial.read();
            if(choice == '\n' || '\r') break;

            if(choice == '1'){
              targetBin = &bin1;
            } else if(choice == '2'){
              targetBin = &bin2;
            } else if(choice == '3'){
              targetBin = &bin3;
            } else if(choice == 'c'){
              Serial.println("Retrieve cancelled.");
              currentState = IDLE;
              retrievePrompt = false;
              break;
            } else {
              Serial.println("Please enter a valid input.");
              break;
            }

            if(targetBin->count > 0){
              retrievePrompt = false;
              moveTo(targetBin->xcord, targetBin->ycord, targetBin->getZRetrieve(), targetBin->rcord);
              setGrab(true, true);
              currentTime = millis();
              Retrieving = MOVE_TO_TARGET;
            } else {
              Serial.println("Your bin is empty, please pick another.");
              retrievePrompt = false;
            }
          }
          break;
        }
        case(MOVE_TO_TARGET):{
          if(millis() - currentTime >= 2000){
            targetBin->count--;
            moveTo(loadingBay.x, loadingBay.y, loadingBay.z, loadingBay.r);
            currentTime = millis();
            Retrieving = DROP_AT_BAY;
          }
          break;
        }
        case(DROP_AT_BAY):{
          if(millis() - currentTime >= 2000){
            setGrab(false, true);
            moveTo(homePose.x,homePose.y,homePose.z,homePose.r);
            currentTime = millis();
            Retrieving = RETURN_HOME;
          }
          break;
        }

        case(RETURN_HOME):{
          if(millis() - currentTime >= 2000){
            Serial.println("Block delivered.");
            currentState = IDLE;
            Retrieving = ASK_FOR_BIN;
          }
          break;
        }
      }
      break;
    }

    case(BIN_FULL):{
      Serial.println("The bin is full for this block.");
      currentState = IDLE;
      break;
    }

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
