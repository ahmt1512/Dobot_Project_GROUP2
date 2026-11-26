#pragma once
#ifndef DOBOTFUNCTIONS_H
#define DOBOTFUNCTIONS_H
#include "Config.h"

void moveTo(float x, float y, float z, float r);
void setGrab(bool GRAB, bool isCtrl);
void setJumpParams(float jumpHeight, float heightLimit);
int readFilteredSensor();
void calibrateBaseline();
void calibrateHome();

#endif