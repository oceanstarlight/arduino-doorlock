#include "common.h"

// InterButton  버튼 누르면 받는 핀 번호
// ServoPin   서보모터 동작 핀
// pushFlag, LockFlag   동작 상황?
// volatile ISR/loop  같이 써서 붙음
// msSave   직전 시간 계산 (채터링)
// digitalPinToInterrupt  핀번호 -> 인터럽트 번호로 변환 // 우노 D2 = int0

Servo servo;
SoftwareSerial bluetooth(BT_RXD, BT_TXD);
volatile bool pushFlag = false, lockFlag = false;
volatile unsigned long msSave = 0;
volatile int count = 0;

void setup() {
  Serial.begin(9600);
  bluetooth.begin(9600);
  pinMode(InterButton, INPUT_PULLUP); // 기본값은 켜짐으로

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(InterButton), pushButton, FALLING);
  servo.attach(ServoPin); 
  servo.detach();
  Doorlock();

  // MsTimer2 내부 인터럽트 세팅
  // 주기마다 불릴 ISR 등록
  MsTimer2::set(100, doorISR);
  // timer 시작
  MsTimer2::start();
}

void loop() {
  if(Serial.available())
  {
    Serial.println("board B is available");
    serialTongShin();
  }

  if(bluetooth.available())
  {
    Serial.println("bt connect");
    bluetoothRe();
  }

  if(pushFlag == true)
  {
    Serial.println("Door Opened");
    Dooropen();
    pushFlag = false;
  }

  if(lockFlag == true)
  {
    Serial.println("Door Closed");
    Doorlock(); 
    lockFlag = false;
  }
}