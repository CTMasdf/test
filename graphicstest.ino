#include <Adafruit_GFX.h>    //
#include <Adafruit_ST7735.h>  //  
#include <AFMotor.h>          // 모터 헤더파일
#include <SPI.h>              // SPI 통신 헤더파일
#include <avr/interrupt.h>    // 인터럽트 헤더파일 


#define TFT_CS         45  // pin 45 
#define TFT_DC         42  // pin 42
#define TFT_RST        44  // pin 44 
#define MAX_BUFFER_SIZE 20  // 문자열 최대 길이 20자
#define ST77XX_LIGHTGREY 0xC618

char Serial_Buffer[MAX_BUFFER_SIZE] = {0};  // 문자열 버퍼
unsigned int buffer_index = 0;              // 현재 버퍼 인덱스
unsigned int mode = 0;
int time;
// 전역 변수 추가
volatile bool modeChangeRequested = false;

AF_DCMotor motorFR(3); // Front Right motor, connected to M3 on the shield
AF_DCMotor motorFL(4); // Front Left motor, connected to M4 on the shield
AF_DCMotor motorRL(1); // Rear Left motor, connected to M1 on the shield
AF_DCMotor motorRR(2); // Rear Right motor, connected to M2 on the shield

const int DEFAULT_SPEED = 150; 

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);



ISR(TIMER2_OVF_vect) {
  TCNT2 = 0xE7; // 1ms
  time++;
  if (time > 10000) { // 10초 경과
    modeChangeRequested = true;  // 전환 요청만 하고
    time = 0;
  }
}

void setup(void) {
  
  tft.initR(INITR_BLACKTAB); 
  tft.fillScreen(ST77XX_BLACK);  // 배경 초기화
  tft.setRotation(1);   // 가로 방향 설정 (0~3 중 1 또는 3이 가로 모드)
  delay(500);
  // Initialize all motors
  motorFR.setSpeed(DEFAULT_SPEED);
  motorFL.setSpeed(DEFAULT_SPEED);
  motorRL.setSpeed(DEFAULT_SPEED);
  motorRR.setSpeed(DEFAULT_SPEED);

  // Set initial state to RELEASE (stopped)
  motorFR.run(RELEASE);
  motorFL.run(RELEASE);
  motorRL.run(RELEASE);
  motorRR.run(RELEASE);  

  // 시리얼 통신을 준비합니다.
  Serial.begin(9600); // 통신속도로 설정
  Serial.flush();     // 시리얼 상의 잔여 데이터가 남지않도록 초기화시킨다.

   // Timer2 설정 (1ms 주기, 프리스케일러 128)
  TCCR2A = 0x00;
  TCCR2B = 0x05;    // 프리스케일러 128
  TCNT2 = 0xE7;     // 1ms 정도 간격으로 인터럽트 발생
  TIMSK2 = 0x01;    // 오버플로우 인터럽트 허용
  sei();            // 전역 인터럽트 허용


}


void loop(){
  /************** 디스플레이 출력함수 ****************/
  if (modeChangeRequested) {
    modeChangeRequested = false;       // 요청 처리 완료
    mode++;
    if (mode >= 7) mode = 0;
    tft.fillScreen(ST77XX_BLACK);      // 안전하게 초기화
  }

  graph(); // 항상 현재 mode에 맞는 그래프 출력
  
  /************** 라즈베리파이 간의 시리얼 통신코드 ****************/
  // 시리얼 통신으로 문자를 입력하기 위한 준비를 합니다.
  if (Serial.available() > 0)  // 시리얼 입력이 있다면
  {
    char Serial_Data = (char)Serial.read();  // 한 글자씩 읽기

    if (Serial_Data == '\n')  // 엔터 입력 시 문자열 처리
    {
      Serial_Buffer[buffer_index] = '\0';  // 문자열 끝 표시

      Serial.print("입력된 문자열 : ");
      Serial.println(Serial_Buffer);

      // 문자열 비교 후 number 변경
      if (strcmp(Serial_Buffer, "forward") == 0)
      {
        mode = 1;
      }
      else if (strcmp(Serial_Buffer, "backward") == 0)
      {
        mode = 2;
      }
      buffer_index = 0;  // 버퍼 초기화
      memset(Serial_Buffer, 0, sizeof(Serial_Buffer));  // 버퍼 클리어
    }
    else  // 엔터가 아닐 경우 버퍼에 저장
    {
      if (buffer_index < MAX_BUFFER_SIZE - 1)
      {
        Serial_Buffer[buffer_index++] = Serial_Data;
      }
    }
  }
}

void graph() {
  switch (mode) {
  // 0: 맑음
  case 0:
    tft.fillCircle(64, 64, 20, ST77XX_YELLOW); // 태양 중심
    for (int angle = 0; angle < 360; angle += 30) {
      float rad = angle * 3.14159 / 180;
      int x1 = 64 + cos(rad) * 25;
      int y1 = 64 + sin(rad) * 25;
      int x2 = 64 + cos(rad) * 35;
      int y2 = 64 + sin(rad) * 35;
      tft.drawLine(x1, y1, x2, y2, ST77XX_ORANGE); // 햇살 색상 강조
    }
    break;

  // 1: 구름 낀 해
  case 1:
    // 태양 일부 가려짐
    tft.fillCircle(50, 50, 18, ST77XX_YELLOW); 
    for (int angle = 0; angle < 360; angle += 45) {
      float rad = angle * 3.14159 / 180;
      int x1 = 50 + cos(rad) * 22;
      int y1 = 50 + sin(rad) * 22;
      int x2 = 50 + cos(rad) * 30;
      int y2 = 50 + sin(rad) * 30;
      tft.drawLine(x1, y1, x2, y2, ST77XX_ORANGE);
    }
    // 구름 (층이 겹치도록 구성)
    tft.fillCircle(70, 60, 18, ST77XX_WHITE);
    tft.fillCircle(85, 55, 15, ST77XX_WHITE);
    tft.fillCircle(60, 55, 15, ST77XX_WHITE);
    tft.fillRect(60, 55, 30, 15, ST77XX_WHITE);
    break;

  // 2: 흐림
  case 2:
    tft.fillCircle(50, 60, 20, ST77XX_LIGHTGREY);
    tft.fillCircle(75, 55, 20, ST77XX_LIGHTGREY);
    tft.fillCircle(95, 60, 20, ST77XX_LIGHTGREY);
    tft.fillRect(55, 60, 40, 20, ST77XX_LIGHTGREY);
    break;

  // 3: 비
  case 3:
    // 구름
    tft.fillCircle(50, 45, 20, ST77XX_WHITE);
    tft.fillCircle(75, 40, 20, ST77XX_WHITE);
    tft.fillCircle(95, 45, 20, ST77XX_WHITE);
    tft.fillRect(55, 45, 40, 15, ST77XX_WHITE);
    // 빗방울 (대각선 스타일)
    for (int i = 0; i < 5; i++) {
      tft.drawLine(55 + i * 15, 65, 60 + i * 15, 80, ST77XX_BLUE);
    }
    break;

  // 4: 비 + 눈
  case 4:
    // 구름
    tft.fillCircle(50, 45, 20, ST77XX_WHITE);
    tft.fillCircle(75, 40, 20, ST77XX_WHITE);
    tft.fillCircle(95, 45, 20, ST77XX_WHITE);
    tft.fillRect(55, 45, 40, 15, ST77XX_WHITE);
    // 비 + 눈
    for (int i = 0; i < 3; i++) {
      tft.drawLine(55 + i * 20, 65, 60 + i * 20, 80, ST77XX_BLUE);       // 비
      tft.drawCircle(65 + i * 20, 90, 2, ST77XX_CYAN);                   // 눈 테두리
      tft.fillCircle(65 + i * 20, 90, 2, ST77XX_CYAN);                   // 눈 중심
    }
    break;

  // 5: 눈
  case 5:
    // 구름
    tft.fillCircle(50, 45, 20, ST77XX_WHITE);
    tft.fillCircle(75, 40, 20, ST77XX_WHITE);
    tft.fillCircle(95, 45, 20, ST77XX_WHITE);
    tft.fillRect(55, 45, 40, 15, ST77XX_WHITE);
    // 눈송이
    for (int i = 0; i < 5; i++) {
      int x = 45 + i * 15;
      int y = 70 + (i % 2) * 10;
      tft.drawCircle(x, y, 3, ST77XX_CYAN);
      tft.drawLine(x - 3, y, x + 3, y, ST77XX_CYAN);
      tft.drawLine(x, y - 3, x, y + 3, ST77XX_CYAN);
    }
    break;
  case 6:

  // 왼쪽 눈 흰자: 더 크고 둥근 네모
  tft.fillRoundRect(35, 45, 40, 30, 8, ST77XX_CYAN);

  // 오른쪽 눈 흰자
  tft.fillRoundRect(95, 45, 40, 30, 8, ST77XX_CYAN);

  // 왼쪽 눈동자: 더 크고 둥근 네모
  //tft.fillRoundRect(45, 55, 25, 15, 6, ST77XX_CYAN);

  // 오른쪽 눈동자
  //tft.fillRoundRect(105, 55, 25, 15, 6, ST77XX_CYAN);
  break;


  }
  
}

// --- Movement Functions (remain the same) ---

// All wheels move FORWARD
void moveForward() {
  motorFR.run(FORWARD);
  motorFL.run(FORWARD);
  motorRL.run(FORWARD);
  motorRR.run(FORWARD);
}

// All wheels move BACKWARD
void moveBackward() {
  motorFR.run(BACKWARD);
  motorFL.run(BACKWARD);
  motorRL.run(BACKWARD);
  motorRR.run(BACKWARD);
}

// Strafe Left:
// Front Right: FORWARD, Front Left: BACKWARD
// Rear Left: FORWARD, Rear Right: BACKWARD
void strafeLeft() {
  motorFR.run(FORWARD);
  motorFL.run(BACKWARD);
  motorRL.run(FORWARD);
  motorRR.run(BACKWARD);
}

// Strafe Right:
// Front Right: BACKWARD, Front Left: FORWARD
// Rear Left: BACKWARD, Rear Right: FORWARD
void strafeRight() {
  motorFR.run(BACKWARD);
  motorFL.run(FORWARD);
  motorRL.run(BACKWARD);
  motorRR.run(FORWARD);
}

// Turn Clockwise:
// Front Right: BACKWARD, Front Left: FORWARD
// Rear Left: FORWARD, Rear Right: BACKWARD
void turnClockwise() {
  motorFR.run(BACKWARD);
  motorFL.run(FORWARD);
  motorRL.run(FORWARD);
  motorRR.run(BACKWARD);
}

// Turn Counter-Clockwise:
// Front Right: FORWARD, Front Left: BACKWARD
// Rear Left: BACKWARD, Rear Right: FORWARD
void turnCounterClockwise() {
  motorFR.run(FORWARD);
  motorFL.run(BACKWARD);
  motorRL.run(BACKWARD);
  motorRR.run(FORWARD);
}

// Diagonal Front-Right:
// Front Right: RELEASE (or slow forward), Front Left: FORWARD
// Rear Left: FORWARD, Rear Right: RELEASE (or slow forward)
void moveDiagonalFR() {
  motorFR.run(RELEASE); // Can also set a very low speed FORWARD
  motorFL.run(FORWARD);
  motorRL.run(FORWARD);
  motorRR.run(RELEASE); // Can also set a very low speed FORWARD
}

// Diagonal Front-Left:
// Front Right: FORWARD, Front Left: RELEASE (or slow forward)
// Rear Left: RELEASE (or slow forward), Rear Right: FORWARD
void moveDiagonalFL() {
  motorFR.run(FORWARD);
  motorFL.run(RELEASE); // Can also set a very low speed FORWARD
  motorRL.run(RELEASE); // Can also set a very low speed FORWARD
  motorRR.run(FORWARD);
}

// Diagonal Rear-Left:
// Front Right: RELEASE (or slow backward), Front Left: BACKWARD
// Rear Left: BACKWARD, Rear Right: RELEASE (or slow backward)
void moveDiagonalRL() {
  motorFR.run(RELEASE); // Can also set a very low speed BACKWARD
  motorFL.run(BACKWARD);
  motorRL.run(BACKWARD);
  motorRR.run(RELEASE); // Can also set a very low speed BACKWARD
}

// Diagonal Rear-Right:
// Front Right: BACKWARD, Front Left: RELEASE (or slow backward)
// Rear Left: RELEASE (or slow backward), Rear Right: BACKWARD
void moveDiagonalRR() {
  motorFR.run(BACKWARD);
  motorFL.run(RELEASE); // Can also set a very low speed BACKWARD
  motorRL.run(RELEASE); // Can also set a very low speed BACKWARD
  motorRR.run(BACKWARD);
}

// Stop all motors
void stopMotors() {
  motorFR.run(RELEASE);
  motorFL.run(RELEASE);
  motorRL.run(RELEASE);
  motorRR.run(RELEASE);
}
