#include <Arduino.h>
#include <Dobot.h>
#include "Config.h"
#include "dobotFunctions.h"

Dobot dobot = Dobot();


int emptyBaseline = 1000;
int emptyThreshold = 920;
int darkThreshold = 720;
int lightThreshold = 520;
bool idlePromt = false;
bool retrievePrompt = false;


Depo bin1 = {315.83f, 11.24f, contactHeight, 0.0f, 0, 3};
Depo bin2 = {280.78f, 125.38f, contactHeight, 0.0f, 0, 3};
Depo bin3 = {51.32f, 258.60f, contactHeight, 0.0f, 0, 3};
BlockType currentBlock = BLOCK1;
Moving_Status Storing = MOVING_TO_BAY;
Retrieving_status Retrieving = ASK_FOR_BIN;
STATUS currentState = IDLE;
Depo* targetBin;
bool blockSeen = false;
unsigned long currentTime = 0;


// byte homing[] = {170, 170, 6, 31, 3, 0, 0, 0, 0, 222};

// put function declarations here:

void setup() {
  dobot.begin();
  calibrateHome();
  setJumpParams(JUMP_PARAMS[0], JUMP_PARAMS[1]);
  pinMode(sensorPin, INPUT);
  calibrateBaseline();
  moveTo(homePose.x,homePose.y,homePose.z,homePose.r);
}

void loop() {
  switch (currentState) {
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
            Serial.println("DARK BLOCK SEEN");
            DEBUG_PRINTLN("DARK BLOCK SEEN");
          } else if (chosenReading > lightThreshold){
            currentBlock = BLOCK2;
            Serial.println("MEDIUM BLOCK SEEN");
            targetBin = &bin2;
            DEBUG_PRINTLN("MEDIUM BLOCK SEEN");
          } else{
            currentBlock = BLOCK1;
            targetBin = &bin1;
            Serial.println("LIGHT BLOCK SEEN");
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

