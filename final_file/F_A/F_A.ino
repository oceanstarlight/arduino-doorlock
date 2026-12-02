#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

const byte rows = 4;
const byte cols = 4;

char keys[rows][cols] = {
  {'1','2','3','A'}, 
  {'4','5','6','B'}, 
  {'7','8','9','C'}, 
  {'*','0','#','D'}
};
byte rowPins[rows] = {4, 3, 2, A0};   // R1~R4
byte colPins[cols] = {5, 6, 7, 8};    // C1~C4
Keypad keypad(makeKeymap(keys), rowPins, colPins, rows, cols);

MFRC522 rfid(10, MFRC522::UNUSED_PIN);   // SS=D10
LiquidCrystal_I2C lcd(0x27, 16, 2);

byte myCard[4] = {0x43, 0x1F, 0x10, 0xF8};
String pw = "";
bool active = false;             // 키패드 활성 상태
unsigned long lastMotion = 0;    // 마지막 움직임 / 키 입력 시각

void prompt() {                  // 1번줄 안내, 커서는 2번째 줄 부터 시작함 
  lcd.clear();
  lcd.print(active ? "Enter PW" : "Wave to start");
  lcd.setCursor(0, 1);
}

int waitResult() {
  char line[24];
  byte n = 0;
  unsigned long t = millis();
  while (millis() - t < 2000) {
    if (!Serial.available()) continue;
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      line[n] = '\0';
      n = 0;
      if (strcmp(line, "OK") == 0) return 1;
      if (strcmp(line, "NO") == 0) return 0;
      continue;
    }
    if (n < sizeof(line) - 1) line[n++] = c;
  }
  return -1;
}

void sendPacket(String data) {
  while (Serial.available()) Serial.read();   // 쌓인 B 디버그 출력 버리기

  Serial.print(data);
  Serial.print('*');                          // '*' 받으면 검사

  int r = waitResult();
  lcd.clear();
  if (r == 1)      lcd.print("ACCESS GRANTED");
  else if (r == 0) lcd.print("ACCESS DENIED");
  else             lcd.print("NO RESPONSE");
  delay(2000);
  pw = "";
  lastMotion = millis();   // 기다리는 동안 타임아웃 지나서 바로 꺼지는 것 방지
  prompt();
}

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  pinMode(9, INPUT);             // PIR OUT
  SPI.begin();
  rfid.PCD_Init();
  prompt();
}

void loop() {
  // PIR : 움직임이 있으면 활성, 10초 동안 움직임·입력이 없으면 비활성
  if (digitalRead(9) == HIGH) {
    lastMotion = millis();
    if (!active) { active = true; prompt(); }
  }
  
  if (active && millis() - lastMotion >= 3000) {
    active = false;
    pw = "";
    prompt();
  }

  if (active) {
    char k = keypad.getKey();
    if (k) {
      lastMotion = millis();
      if (k == '*')                { if (pw.length() > 0) sendPacket(pw); }  // 전송
      else if (k == '#')           { pw = ""; prompt(); }                    // 전체 지우기
      else if (k >= '0' && k <= '9' && pw.length() < 9) { pw += k; lcd.print('*'); }
    }
  }
    // RFID 항상 동작
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    char uid[9];
    for (byte i = 0; i < 4; i++) sprintf(uid + i * 2, "%02X", rfid.uid.uidByte[i]);
    rfid.PICC_HaltA();
    sendPacket(uid);        // "431F10F8*" 전송
  }
}