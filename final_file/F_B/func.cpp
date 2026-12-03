#pragma once
#include "common.h"

void pushButton()
{
  // 지금 시간 - 직전 시간이 300 이상이면 직전 시간을 지금 시간으로 갱신
  // 마지막 버튼 누름 이후 300ms 동안 아무것도 없다면
  // 채터링 방지 == 튐 방지
  if(millis() - msSave >= 300) 
  {
    pushFlag = true;
    msSave = millis();
  }
}

void moveServo(int angle)
{
  servo.write(angle);
  // 서보 떨림 방지용 함수
  servo.attach(ServoPin);
  delay(500);
  //신호 끄기
  servo.detach();
}

void doorISR()
{
  if(count > 0)
  {
    count--;
    if(count == 0)
    {
      lockFlag = true;
    }
  }
}

void Dooropen()
{
  // LED 단
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);
  // Servo 구동 및 3초 대기
  moveServo(90);
  count = 30;
}

void Doorlock()
{
  digitalWrite(RED_LED, HIGH);
  digitalWrite(GREEN_LED, LOW);
  Serial.println("locked");
  moveServo(0);
}

void serialTongShin()
{
  while (Serial.available()) 
  {
    const char cardUID[9] = {"431F10F8"};
    static char KP[10];
    static int len = 0;

    char c = Serial.read();
    if(c == '\r' || c == '\n' || c == '*')
    {
      if (len == 0)  continue;
      // '*'을 널로
      KP[len] = '\0';
      len = 0;

      if(strcmp(KP, passwd) == 0 || strcmp(KP, cardUID) == 0)
      {
        Serial.println("OK");
        Dooropen();
      }
      else Serial.println("NO");
    }
    else if (len < sizeof(KP) - 1) { KP[len++] = c; }
  }
}

void bluetoothRe() 
{
  static char BT[8];
  static int len = 0;
  while (bluetooth.available()) 
  {
    char c = bluetooth.read();
    if(c == '\r' || c == '\n' || c == '*')
    {
      if (len == 0)  continue;
      // '*'을 널로
      BT[len] = '\0';
      len = 0;

      if(strcmp(BT, passwd) == 0) Dooropen();
    }
    else if (len < sizeof(BT) - 1) { BT[len++] = c; }
  }
}