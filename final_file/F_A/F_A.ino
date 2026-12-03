#include "common.h"

char keys[4][4] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};


byte rowPins[4] = {4, 3, 2, A0};
byte colPins[4] = {5, 6, 7, 8};


Keypad keypad(makeKeymap(keys), rowPins, colPins, 4, 4);
MFRC522 rfid(10, MFRC522::UNUSED_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2);
String pw = "";
bool active = false;
unsigned long lastMotion = 0;


void setup() {
  Serial.begin(9600);
  pinMode(9, INPUT);
  lcd.init();
  lcd.backlight();
  SPI.begin();
  rfid.PCD_Init();
  prompt();
}


void loop() {
  if (digitalRead(9) == HIGH) 
  {
    lastMotion = millis();
    if (!active) { active = true; prompt(); }
  }

  if (active && millis() - lastMotion >= 3000) 
  {
    active = false;
    pw = "";
    prompt();
  }

  if (active) 
    checkKeypad();
  
  checkRFID();
}