#pragma once
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <Servo.h>
#include <MsTimer2.h>

#define BT_RXD 8
#define BT_TXD 9

const char passwd[5] = {"1234"};
const int InterButton = 2;
const int ServoPin = 7;
const int RED_LED = 12;
const int GREEN_LED = 10;

extern Servo servo;
extern SoftwareSerial bluetooth;
extern volatile int count;
extern volatile bool pushFlag;
extern volatile bool lockFlag;
extern volatile unsigned long msSave;

void pushButton();
void moveServo(int angle);
void doorISR();
void Dooropen();
void Doorlock();
void serialTongShin();
void bluetoothRe();