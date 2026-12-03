#pragma once
#include <Arduino.h>
#include <SoftwareSerial.h>
// 서보 모터
#include <Servo.h>
// 내부 인터럽트 타이머
#include <MsTimer2.h>

// 블루투스 핀
#define BT_RXD 8
#define BT_TXD 9

// 비번 설정
const char passwd[5] = {"1234"};
// 내부 열림 버튼 (외부 인터럽트)
const int InterButton = 2;
// 서보 모터 핀
const int ServoPin = 7;
// LED 핀
const int RED_LED = 12;
const int GREEN_LED = 10;

// 외부 파일에 정의된 변수 extern
extern Servo servo;
extern SoftwareSerial bluetooth;
extern volatile int count;
extern volatile bool pushFlag;
extern volatile bool lockFlag;
extern volatile unsigned long msSave;

// 각 사용 함수들
// 버튼 누름 감지
void pushButton();
// 서보 동작 함수
void moveServo(int angle);
// ISR 채터링 잡기 및 내부 인터럽트
void doorISR();
// 문 열림
void Dooropen();
// 문 닫힘
void Doorlock();
// UART 시리얼 통신 함수
void serialTongShin();
// 블루투스 함수
void bluetoothRe();
