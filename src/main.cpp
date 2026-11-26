#include <Arduino.h>
#include <Dobot.h>
#include "Config.h"
#include "dobotFunctions.h"

Dobot dobot = Dobot();

// necessary variables that dictate the values for the sensor, and the booleans for the prompts.
int emptyBaseline = 1000;
int emptyThreshold = 920;
int darkThreshold = 720;
int lightThreshold = 520;
bool idlePromt = false;
bool retrievePrompt = false;

// necessary variables dictacting where the bins are, what status the dobot is in or pointers for some of the variables.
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
  calibrateHome(); // calibrates the dobot arm so the coordinants stay consistent between runs
  setJumpParams(JUMP_PARAMS[0], JUMP_PARAMS[1]); // sets the parameters for the JUMP_XYZ movement so that it doesnt try to overextend beyond its reach.
  pinMode(sensorPin, INPUT);
  calibrateBaseline(); // calibrates the sensor according to the light levels of the enviorment.
  moveTo(homePose.x,homePose.y,homePose.z,homePose.r); // moves the arm to the default position.
}

void loop() {
  switch (currentState) {
    //This case statement handles the prompts for when the arm is idle, asking for which mode to be put in so it can either retrieve or store.
    case(IDLE):{
      if(!idlePromt){
        Serial.println("Enter 's' to store, 'r' to retrieve:");
        idlePromt = true;
        currentTime = millis();
      }

      //the if statement below prints out a prompt asking to choose a mode every 2 seconds.
      if(millis() - currentTime >= 2000){
        Serial.println("Please enter a prompt.");
        currentTime = millis();
      }


      // this checks whether an input was given or not, if Serial.available is a value above 0 that means an input was detected.
      if(Serial.available() > 0){
        char modeDec = Serial.read();
        if(modeDec == '\n' || modeDec == '\r') break;

        //handles the logic of which input means what, "s" means store mode, "r" means retrieve and everything else is invalid.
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

    //this case statements handles the detection of blocks.
    case(LOOK_FOR_BLOCK):{
      //this if statement checks whether the sensor detected anything or not.
      if(readFilteredSensor() < emptyThreshold){
        //this if statement handles the logic of whether the block was seen or not, setting blockSeen to true if the block was detected.
        if(!blockSeen){
          blockSeen = true;
          currentTime = millis();
        } else if (millis() - currentTime >= 250){
          int chosenReading = readFilteredSensor();
          blockSeen = false;


          // these if else statements differentiate the blocks using the values from the sensor, different ranges given from the sensor mean different reflection values off the blocks, that is how it differentiates.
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

          //this handles the logic behind checking whether the seen blocks bin was full or not.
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

    // This case statement handles the logic behind storing blocks.
    case(STORE_BLOCK):{
      switch(Storing){
        //this handles moving the arm to the loading bay and then activating the suction to grab.
        case(MOVING_TO_BAY):{
          moveTo(loadingBay.x, loadingBay.y, loadingBay.z, loadingBay.r);
          setGrab(true, true);
          currentTime = millis();
          Storing = MOVING_TO_BIN;
          break;
        }

        // This is the logic behind moving the arm to the desired bin. 
        case(MOVING_TO_BIN):{
          if(millis() - currentTime >= 2000){
            moveTo(targetBin->xcord, targetBin->ycord, targetBin->getZDrop(), targetBin->rcord);
            currentTime = millis();
            Storing = RELEASE_BLOCK;
          }
          break;
        }

        //This causes the block to release on the desired bin and increments the count by 1. Also moving the arm to the home position after the block was released.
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

        // This is the last line of the block storing, looping everything arround by setting the state to idle.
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

    // this case statement handles the logic behind retrieving blocks from the bins.
    case(RETRIEVE_BLOCK):{
      switch(Retrieving){
        case(ASK_FOR_BIN):{
          // this checks whether the prompt was already shown or not, if it was shown already it wont be shown again.
          if(!retrievePrompt){
            Serial.println("Please pick from bins 1, 2 and 3. Or to cancel, press c.");
            retrievePrompt = true;
          }


          // this just checks whether an input was given or not, Serial.available will give a value above 0 if a character was inputted.
          if(Serial.available() > 0){
            char choice = Serial.read();

            // simple selection system for the desired bin.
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

            if(targetBin->count > 0){ //This if statement is the logic behind the targeting system, if the bin has blocks it will start moving to it, if its empty it will tell you that there are no blocks in the selected bin.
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
        // This case moves the arm to the loading bay after grabbing the block. Also decreases the count by 1.
        case(MOVE_TO_TARGET):{ 
          if(millis() - currentTime >= 2000){
            targetBin->count--;
            moveTo(loadingBay.x, loadingBay.y, loadingBay.z, loadingBay.r);
            currentTime = millis();
            Retrieving = DROP_AT_BAY;
          }
          break;
        }
        case(DROP_AT_BAY):{ // This case drops the retrieved block to the loading bay.
          if(millis() - currentTime >= 2000){
            setGrab(false, true);
            moveTo(homePose.x,homePose.y,homePose.z,homePose.r);
            currentTime = millis();
            Retrieving = RETURN_HOME;
          }
          break;
        }

        case(RETURN_HOME):{ // This case loops everything back by setting the state to IDLE and is the final case for retrieving.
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

    case(BIN_FULL):{ //This case is the logic for when the bin for the block is full.
      Serial.println("The bin is full for this block.");
      currentState = IDLE;
      break;
    }

  }
}

