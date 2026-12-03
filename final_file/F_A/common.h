#pragma once
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Keypad.h>

extern String pw;       
extern bool active;
extern unsigned long lastMotion;
extern LiquidCrystal_I2C lcd;    
extern Keypad keypad;
extern MFRC522 rfid;

void sendPacket(const String& data);
void prompt();
void checkKeypad();
void checkRFID();