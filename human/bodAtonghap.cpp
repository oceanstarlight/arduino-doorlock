#include <Wire.h>
#include <SPI.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

// ------------------------------
// LCD
// ------------------------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ------------------------------
// RFID
// ------------------------------
#define SS_PIN 10
#define RST_PIN 9

MFRC522 rfid(SS_PIN, RST_PIN);

byte authorizedUID[] = { 0x43, 0x1F, 0x10, 0xF8 };
const byte uidLength = 4;

// ------------------------------
// Motion Sensor (HC-SR501)
// ------------------------------
#define MOTION_PIN A1

bool motionActive = false;
unsigned long motionTime = 0;
const unsigned long motionDuration = 10000; // 10초

// ------------------------------
// Keypad
// ------------------------------
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte rowPins[ROWS] = { 2, 3, 4, 5 };
byte colPins[COLS] = { 6, 7, 8, A0 };

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ------------------------------
// Password
// ------------------------------
const char password[] = "1234";

char inputPassword[5];
byte inputLength = 0;

// ------------------------------
// Door State
// ------------------------------
bool doorOpen = false;

unsigned long openTime = 0;
const unsigned long openDuration = 3000; // 3초


// ------------------------------
// 비밀번호 초기화
// ------------------------------
void resetPassword() {

    inputLength = 0;
    inputPassword[0] = '\0';
}


// ------------------------------
// 대기 화면
// ------------------------------
void showHome() {

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("DOOR LOCK SYSTEM");

    lcd.setCursor(0, 1);
    lcd.print("Waiting Motion");
}


// ------------------------------
// 모션 감지 화면
// ------------------------------
void showMotionScreen() {

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("MOTION DETECTED");

    lcd.setCursor(0, 1);
    lcd.print("Scan Card / PW");
}


// ------------------------------
// 문 열림
// ------------------------------
void accessGranted(const char* method) {

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("OPEN DOOR");

    lcd.setCursor(0, 1);
    lcd.print("ACCESS GRANTED");

    doorOpen = true;
    openTime = millis();

    motionActive = false;
    resetPassword();
}


// ------------------------------
// 접근 거부
// ------------------------------
void accessDenied(const char* method) {

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("ACCESS DENIED");

    lcd.setCursor(0, 1);
    lcd.print(method);

    resetPassword();
    delay(1500);

    // 문이 닫혀 있고 모션 인증 시간 내라면
    // 인증 화면으로 돌아가기
    if (motionActive && !doorOpen) {
        showMotionScreen();
    }
    else {
        showHome();
    }
}


// ------------------------------
// 모션센서 확인
// ------------------------------
void checkMotion() {

    // 센서가 사람의 움직임을 감지하면 HIGH
    if (digitalRead(MOTION_PIN) == HIGH) {

        // 최초 감지
        if (!motionActive) {

            motionActive = true;
            resetPassword();

            showMotionScreen();
        }

        // 움직임이 감지될 때마다 시간 갱신
        motionTime = millis();
    }

    // 마지막 감지 후 10초가 지나면 종료
    if (motionActive && millis() - motionTime >= motionDuration) {

        motionActive = false;
        resetPassword();

        showHome();
    }
}


// ------------------------------
// RFID 확인
// ------------------------------
void checkRFID() {

    if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial())
        return;

    for (byte i = 0; i < rfid.uid.size; i++) {

        Serial.print(rfid.uid.uidByte[i], HEX);
        Serial.print(" ");
    }

    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
}


// ------------------------------
// 키패드 확인
// ------------------------------
void checkKeypad() {

    char key = keypad.getKey();

    if (key == NO_KEY)
        return;

    // '*' : 입력 초기화
    if (key == '*') {

        resetPassword();

        lcd.setCursor(0, 1);
        lcd.print("                ");

        lcd.setCursor(0, 1);
        lcd.print("PW: ");

        return;
    }

    // '#' : 비밀번호 확인
    if (key == '#') {

        inputPassword[inputLength] = '\0';

        if (strcmp(inputPassword, password) == 0) {

            accessGranted("KEY SUCCESS");

        }
        else {

            accessDenied("KEY FAILED");
        }

        return;
    }

    // 숫자 입력
    if (key >= '0' && key <= '9') {

        // 첫 번째 숫자 입력
        if (inputLength == 0) {

            lcd.setCursor(0, 1);
            lcd.print("                ");

            lcd.setCursor(0, 1);
            lcd.print("PW: ");
        }

        // 최대 4자리
        if (inputLength < 4) {

            inputPassword[inputLength] = key;
            inputLength++;

            inputPassword[inputLength] = '\0';

            lcd.setCursor(0, 1);
            lcd.print("PW: ");

            for (byte i = 0; i < inputLength; i++) {

                lcd.print("*");
            }
        }
    }
}

// ------------------------------
// 초기 설정
// ------------------------------
void setup() {

    Serial.begin(9600);

    // 모션센서
    pinMode(MOTION_PIN, INPUT);

    // RFID
    SPI.begin();
    rfid.PCD_Init();

    // LCD
    lcd.init();
    lcd.backlight();

    resetPassword();

    lcd.setCursor(0, 0);
    lcd.print("DOOR LOCK SYSTEM");

    lcd.setCursor(0, 1);
    lcd.print("Initializing...");

    delay(2000);

    showHome();
}


// ------------------------------
// 반복 실행
// ------------------------------
void loop() {

    // 문이 닫힌 상태
    if (!doorOpen) {
        // 모션 감지 확인
        checkMotion();

        // 모션이 감지된 경우에만 인증
        if (motionActive) {

            checkRFID();
            checkKeypad();
        }
    }
}
