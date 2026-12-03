#include "common.h"

void prompt() 
{                  // 1번줄 안내, 커서는 2번째 줄 부터 시작함 
  lcd.clear();
  lcd.print( active ? "Enter PW" : "Wave to start" );
  lcd.setCursor(0, 1);
}

static int waitResult() {
  char line[24];
  byte n = 0;
  unsigned long t = millis();

  while (millis() - t < 2000) 
  {
    if (!Serial.available()) 
      continue;

    char c = Serial.read();

    if (c == '\r') continue;
    if (c == '\n') 
    {
      line[n] = '\0';
      n = 0;

      if (strcmp(line, "OK") == 0) 
        return 1;
      if (strcmp(line, "NO") == 0) 
        return 0;
      continue;
    }
    if (n < sizeof(line) - 1) 
      line[n++] = c;
  }
  return -1;
}

void sendPacket(const String& data) {
  while (Serial.available()) Serial.read();   // 쌓인 B 디버그 출력 버리기

  Serial.print(data);
  Serial.print('*');                          // '*' 받으면 검사

  int r = waitResult();
  lcd.clear();

  if (r == 1)      
    lcd.print("ACCESS GRANTED");
  else if (r == 0) 
    lcd.print("ACCESS DENIED");
  else             
    lcd.print("NO RESPONSE");

  delay(2000);
  pw = "";
  lastMotion = millis();   // 기다리는 동안 바로 꺼지는 것 방지
  prompt();
}

void checkKeypad() {
  char k = keypad.getKey();

  if (!k) 
    return;

  lastMotion = millis();

  if (k == '*')      
  { 
    if (pw.length() > 0) 
      sendPacket(pw); 
  }
  else if (k == '#') 
  { 
    pw = ""; prompt(); 
  }
  else if (k >= '0' && k <= '9' && pw.length() < 9) 
  { 
    pw += k; lcd.print('*'); 
  }
}

void checkRFID() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) 
    return;

  char uid[9];
  for (byte i = 0; i < 4; i++) 
    sprintf(uid + i * 2, "%02X", rfid.uid.uidByte[i]);

  rfid.PICC_HaltA();
  sendPacket(uid);
}