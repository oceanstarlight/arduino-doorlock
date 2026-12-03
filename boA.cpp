// 보드 A : PIR → 키패드 활성, 키패드·RFID 입력을 모아서 보드 B 로 전송 (비밀번호/UID 검사는 B 에서)
// 통신 : A D1(TX) → B D0(RX), A D0(RX) ← B D1(TX), GND 공통, 9600bps
// 패킷 : "1234*" (키패드) / "431F10F8*" (RFID UID 16진수) → B 는 '*' 를 만나면 한 번에 검사
// ※ D0, D1 을 통신에 쓰니까 업로드할 때는 두 보드 모두 D0, D1 선을 빼고 업로드할 것
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

const byte rows = 4; //four rows
const byte cols = 4; //four columns

char keys[rows][cols] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[rows] = {4, 3, 2, A0};   // R1~R4
byte colPins[cols] = {5, 6, 7, 8};    // C1~C4
Keypad keypad(makeKeymap(keys), rowPins, colPins, rows, cols);

MFRC522 rfid(10, MFRC522::UNUSED_PIN);   // SS=D10, RST 는 3.3V 직결
LiquidCrystal_I2C lcd(0x27, 16, 2);

// 키패드 입력 저장 (B 의 수신 버퍼에 맞춰 최대 9자리 + 널)
char pw[10];
byte len = 0;
bool active = false;             // 키패드 활성 상태
unsigned long lastMotion = 0;    // 마지막 움직임·키 입력 시각

void clearPw() {
  len = 0;
  pw[0] = '\0';
}

void prompt() {                  // 1줄 안내, 커서는 2줄 처음 (여기에 * 표시)
  lcd.clear();
  lcd.print(active ? "Enter PW" : "Wave to start");
  lcd.setCursor(0, 1);
}

// B 응답을 한 줄씩 읽어서 "OK" = 1, "NO" = 0, 2초 동안 응답 없으면 -1
// B 의 디버그 출력("board B is available" 등)은 OK/NO 가 아니니까 무시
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

// 모아둔 데이터를 '*' 붙여서 한 번에 B 로 전송하고, B 의 판정 결과를 LCD 에 표시
void sendPacket(const char* data) {
  while (Serial.available()) Serial.read();   // 전에 쌓인 B 디버그 출력 버리기
  Serial.print(data);
  Serial.print('*');
  int r = waitResult();
  lcd.clear();
  if (r == 1)      lcd.print("ACCESS GRANTED");
  else if (r == 0) lcd.print("ACCESS DENIED");
  else             lcd.print("NO RESPONSE");
  delay(2000);
  clearPw();
  prompt();
}

void setup() {
  Serial.begin(9600);            // D0, D1 = 보드 B 와 통신 (디버그 출력 쓰면 B 로 가니까 쓰지 말 것)
  lcd.init();
  lcd.backlight();
  pinMode(9, INPUT);             // PIR OUT
  SPI.begin();
  rfid.PCD_Init();
  clearPw();
  prompt();
}

void loop() {
  // PIR : 움직임이 있으면 활성, 일정 시간 동안 움직임·입력이 없으면 비활성
  if (digitalRead(9) == HIGH) {
    lastMotion = millis();
    if (!active) { active = true; prompt(); }
  }

  if (active && millis() - lastMotion >= 3000) {
    active = false;
    clearPw();
    prompt();
  }

  // 키패드 : 활성일 때만 읽음
  if (active) {
    char k = keypad.getKey();
    if (k) {
      lastMotion = millis();
      if (k == '*') {                          // '*' : 지금까지 모은 입력 전송
        if (len > 0) sendPacket(pw);
      }
      else if (k == '#') {                     // '#' : 입력 전체 지우기
        clearPw();
        prompt();
      }
      else if (k >= '0' && k <= '9' && len < sizeof(pw) - 1) {   // 숫자만 저장
        pw[len++] = k;
        pw[len] = '\0';
        lcd.print('*');
      }
    }
  }

  // RFID : 항상 동작, UID 4바이트를 16진수 8글자로 바꿔서 전송
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    char uid[9];
    for (byte i = 0; i < 4; i++) {
      sprintf(uid + i * 2, "%02X", rfid.uid.uidByte[i]);
    }
    rfid.PICC_HaltA();
    sendPacket(uid);
  }
}
