#include <SPI.h>
#include <TFT_eSPI.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

const char* ssid        = "Wifi_name";
const char* password    = "wifi_password";
String openWeatherKey   = "APiKey";
String city             = "Sidoarjo";
String countryCode      = "ID";

#define PIN_BUZZER 12
#define KNOCK_THRESHOLD 15.0
const long utcOffsetInSeconds = 25200; // WIB (GMT+7)

TFT_eSPI tft = TFT_eSPI();
Adafruit_MPU6050 mpu;
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", utcOffsetInSeconds);

int currentMode = 0; 
int currentRotation = 0;

enum PetState { IDLE, BEGGING, HAPPY, DIZZY, HUNGRY, SLEEP_NAP, SLEEP_NIGHT, NIGHT_WAKE };
PetState petState = IDLE;

int dailyMood = 0;     
unsigned long begInterval = 1200000;
unsigned long lastBegTime = 0;       

int ignoredBegs = 0;
unsigned long stateTimer = 0;
unsigned long lastActionTime = 0;
bool isSongPlayed = false;
int lastMealHour = -1;

bool nextGameIsDice = true; 
bool gameWaiting = true;
int pomoOptionIndex = 0;
int pomoOptions[] = {25, 50, 120, 180};
unsigned long pomoStartTime = 0;
unsigned long pomoPauseTime = 0;
bool pomoRunning = false;
bool pomoIsBreak = false;
int pomoWorkDuration = 25;
int pomoBreakDuration = 5;
unsigned long nextBreakTime = 0;
bool diceRolling = false;
unsigned long lastWeatherTime = 0;
String tempMain = "--";
int lastMinute = -1;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);

  tft.init();
  tft.fillScreen(TFT_BLACK);

  if (!mpu.begin()) {
    tft.setTextColor(TFT_RED); tft.drawString("GYRO ERROR", 40, 120);
    while (1);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.drawString("Connecting...", 40, 110, 2);
  WiFi.begin(ssid, password);
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 15) {
    delay(500); retry++;
  }
  
  timeClient.begin();
  timeClient.update();

  randomizeMood(); 
  lastBegTime = millis(); 
  
  playTone("START");
}

void loop() {
  static unsigned long lastNtpUpdate = 0;
  if (millis() - lastNtpUpdate > 60000) {
    timeClient.update();
    lastNtpUpdate = millis();
  }
  
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  float force = sqrt(a.acceleration.x*a.acceleration.x + a.acceleration.y*a.acceleration.y + a.acceleration.z*a.acceleration.z);

  if (force < 13.0) { 
    int newMode = currentMode;
    int newRot = currentRotation;

    if (a.acceleration.x < -6.0) { newMode = 0; newRot = 0; }      
    else if (a.acceleration.y < -6.0) { newMode = 1; newRot = 1; } 
    else if (a.acceleration.y > 6.0) { newMode = 2; newRot = 3; }  
    else if (a.acceleration.x > 6.0) { newMode = 3; newRot = 2; }  

    if (newMode != currentMode) {
      if (currentMode == 2) { 
         pomoRunning = false;
         pomoIsBreak = false;
      }
      if (newMode == 3) { 
         nextGameIsDice = !nextGameIsDice; 
         gameWaiting = true;
      }

      if (newMode == 2) {
         pomoRunning = true;
         pomoStartTime = millis();
         pomoWorkDuration = pomoOptions[pomoOptionIndex];
         nextBreakTime = millis() + (pomoWorkDuration * 60000);
      }

      currentMode = newMode;
      currentRotation = newRot;
      tft.setRotation(currentRotation);
      tft.fillScreen(TFT_BLACK);
      
      diceRolling = false;
      playTone("SWITCH");
      delay(500);
    }
  }

  switch (currentMode) {
    case 0: logicPet(force); break;
    case 1: logicClock(); break;
    case 2: logicPomodoro(force); break;
    case 3: logicGame(force); break;
  }

  if (millis() - lastWeatherTime > 900000) { 
    getWeather(); lastWeatherTime = millis();
  }
  delay(20);
}

//FUNGSI MOOD
void randomizeMood() {
  int r = random(0, 100);
  
  if (r < 20) dailyMood = -1;      // Bad
  else if (r > 70) dailyMood = 1;  // Good
  else dailyMood = 0;              // Normal

  if (dailyMood == 1) {
    begInterval = random(12, 16) * 60000; 
  } 
  else if (dailyMood == -1) {
    begInterval = 60 * 60000;
  } 
  else {
    begInterval = random(20, 31) * 60000;
  }
}

//LOGIKA PET
void logicPet(float force) {
  int hour = timeClient.getHours();
  
  if ((hour >= 23 || hour < 7) && petState != NIGHT_WAKE) {
    if (petState != SLEEP_NIGHT) { petState = SLEEP_NIGHT; isSongPlayed = false; }
  }
  else if (hour >= 7 && hour < 23 && petState == SLEEP_NIGHT) {
    petState = IDLE; randomizeMood(); playTone("START");
  }

  if ((hour == 9 || hour == 13 || hour == 19) && petState == IDLE) {
    if (hour != lastMealHour) petState = HUNGRY;
  }

  switch (petState) {
    case IDLE:
      if (millis() - lastActionTime > 3000) {
        blinkEyes();
        if (dailyMood == 1) drawEyes("MOOD_GOOD", random(-15, 15), 0);
        else if (dailyMood == -1) drawEyes("MOOD_BAD", random(-15, 15), 0);
        else drawEyes("NORMAL", random(-15, 15), 0);
        lastActionTime = millis();
      }
      if (millis() - lastBegTime > begInterval) {
        petState = BEGGING;
        stateTimer = millis();
        drawEyes("BEG", 0, 0);
        playTone("BEG");
        lastBegTime = millis();
      }
      if (force > KNOCK_THRESHOLD) {
        petState = DIZZY; stateTimer = millis(); playTone("DIZZY"); drawEyes("SHOCK", 0, 0);
      }
      break;

    case BEGGING:
      if (force > KNOCK_THRESHOLD) {
        petState = HAPPY; stateTimer = millis(); ignoredBegs = 0; playTone("HAPPY"); drawEyes("HAPPY", 0, 0);
      } else if (millis() - stateTimer > 10000) {
        ignoredBegs++; petState = IDLE;
        // Kalau dicuekin, minta lagi 5 menit kemudian (biar ga lama nunggu)
        lastBegTime = millis() - (begInterval - 300000); 
        
        if (ignoredBegs >= 3) { petState = SLEEP_NAP; stateTimer = millis(); ignoredBegs = 0; }
      }
      break;

    case HAPPY:
      if (millis() - stateTimer > 3000) { petState = IDLE; tft.fillScreen(TFT_BLACK); }
      break;

    case DIZZY:
      if (millis() - stateTimer > 2000) { petState = IDLE; tft.fillScreen(TFT_BLACK); }
      break;

    case HUNGRY:
      drawIcon("FOOD");
      if (force > KNOCK_THRESHOLD) {
        petState = HAPPY; stateTimer = millis(); lastMealHour = hour; playTone("EAT");
      }
      if (millis() % 2000 < 100) tone(PIN_BUZZER, 500, 50);
      break;

    case SLEEP_NAP:
      drawEyes("SLEEP", 0, 0);
      if (millis() % 2000 < 500) tone(PIN_BUZZER, 100, 50); 
      if (force > KNOCK_THRESHOLD || (millis() - stateTimer > 1800000)) {
        petState = IDLE; randomizeMood(); playTone("START");
      }
      break;

    case SLEEP_NIGHT:
      drawEyes("SLEEP", 0, 0);
      if (!isSongPlayed) { playTwinkleStar(); isSongPlayed = true; }
      if (force > KNOCK_THRESHOLD) {
        petState = NIGHT_WAKE; stateTimer = millis(); playTone("SWITCH"); tft.fillScreen(TFT_BLACK);
      }
      break;

    case NIGHT_WAKE:
      if (millis() - stateTimer > 300000) petState = SLEEP_NIGHT;
      if (millis() - lastActionTime > 3000) { drawEyes("NORMAL", 0, 0); lastActionTime = millis(); }
      break;
  }
}

void drawEyes(String type, int offsetX, int offsetY) {
  int xL=60, xR=180, y=120;
  
  if (type == "NORMAL" || type == "MOOD_GOOD" || type == "MOOD_BAD") {
    tft.fillCircle(xL, y, 40, TFT_WHITE); tft.fillCircle(xR, y, 40, TFT_WHITE);

    if (type == "MOOD_GOOD") {
      tft.fillCircle(xL, y+45, 45, TFT_BLACK); // Geser jauh ke bawah
      tft.fillCircle(xR, y+45, 45, TFT_BLACK); 
    } 
    else if (type == "MOOD_BAD") {
      tft.fillCircle(xL, y-45, 45, TFT_BLACK); // Geser jauh ke atas
      tft.fillCircle(xR, y-45, 45, TFT_BLACK);
    }

    tft.fillCircle(xL+offsetX, y+offsetY, 15, TFT_BLACK); 
    tft.fillCircle(xR+offsetX, y+offsetY, 15, TFT_BLACK);
  }
  else if (type=="HAPPY") {
    tft.fillScreen(TFT_BLACK); tft.fillTriangle(xL-30, y+10, xL, y-30, xL+30, y+10, TFT_GREEN); tft.fillTriangle(xR-30, y+10, xR, y-30, xR+30, y+10, TFT_GREEN);
  } else if (type=="SLEEP") {
    tft.fillScreen(TFT_BLACK); tft.drawLine(xL-30, y, xL+30, y, TFT_BLUE); tft.drawLine(xR-30, y, xR+30, y, TFT_BLUE);
  } else if (type=="BEG") {
    tft.fillCircle(xL, y, 45, TFT_CYAN); tft.fillCircle(xR, y, 45, TFT_CYAN);
    tft.fillCircle(xL, y-10, 15, TFT_BLACK); tft.fillCircle(xR, y-10, 15, TFT_BLACK);
  } else if (type=="SHOCK") {
    tft.fillScreen(TFT_BLACK); tft.drawLine(xL-30, y-30, xL+30, y+30, TFT_RED); tft.drawLine(xL+30, y-30, xL-30, y+30, TFT_RED);
    tft.drawLine(xR-30, y-30, xR+30, y+30, TFT_RED); tft.drawLine(xR+30, y-30, xR-30, y+30, TFT_RED);
  }
}

// STUDY TIMER
void logicPomodoro(float force) {
  if (force > KNOCK_THRESHOLD) {
    pomoOptionIndex++; 
    if (pomoOptionIndex > 3) pomoOptionIndex = 0;

    pomoWorkDuration = pomoOptions[pomoOptionIndex];
    pomoStartTime = millis(); 
    pomoRunning = true;
    pomoIsBreak = false;
    nextBreakTime = millis() + (pomoWorkDuration * 60000);
    
    playTone("SWITCH"); 
    tft.fillScreen(TFT_BLACK); 
    delay(500); 
  }

  if (pomoRunning) {
    unsigned long now = millis();
    unsigned long totalSeconds = pomoWorkDuration * 60; // Pakai durasi yg sudah diset
    
    unsigned long elapsed = (now - pomoStartTime) / 1000;
    
    if (elapsed >= totalSeconds) {
      tft.fillScreen(TFT_RED); tft.setTextColor(TFT_WHITE, TFT_RED); tft.drawString("SELESAI!", 50, 110, 4);
      playTone("ALARM"); delay(2000); pomoRunning = false;
    } 
    else if (!pomoIsBreak && now > nextBreakTime && pomoOptions[pomoOptionIndex] > 50) {
      pomoIsBreak = true; pomoPauseTime = now + (pomoBreakDuration * 60000); playTone("HAPPY");
    } 
    else if (pomoIsBreak) {
      if (now > pomoPauseTime) {
        pomoIsBreak = false; nextBreakTime = now + (pomoWorkDuration * 60000); playTone("START"); tft.fillScreen(TFT_BLACK);
      } else {
        blinkEyes(); drawEyes("HAPPY", 0, 0);
        tft.setTextColor(TFT_GREEN, TFT_BLACK); tft.drawString("ISTIRAHAT", 65, 160, 2);
      }
    } 
    else {
      long remaining = totalSeconds - elapsed;
      int m = remaining / 60; int s = remaining % 60;
      String timerStr = String(m) + ":" + (s < 10 ? "0" : "") + String(s);
      
      int angle = map(elapsed, 0, totalSeconds, 0, 360);
      tft.drawArc(120, 120, 110, 100, 0, angle, TFT_ORANGE, TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK); tft.setTextSize(6); tft.drawString(timerStr, 40, 95);
      
      tft.setTextSize(2); tft.setTextColor(TFT_ORANGE, TFT_BLACK);
      if (pomoOptions[pomoOptionIndex] >= 60) tft.drawString("TARGET: " + String(pomoOptions[pomoOptionIndex]/60) + " JAM", 55, 60);
      else tft.drawString("TARGET: " + String(pomoOptions[pomoOptionIndex]) + " MIN", 55, 60);
    }
  }
}

void drawIcon(String type) {
  tft.fillScreen(TFT_BLACK);
  if(type == "FOOD") { tft.setTextColor(TFT_ORANGE); tft.drawString("MAKAN", 60, 100, 4); tft.drawString("DONG!", 70, 140, 4); }
}

void drawDiceFace(int num) {
  tft.fillScreen(TFT_BLACK); tft.fillRoundRect(60, 60, 120, 120, 20, TFT_WHITE);
  int c=120, L=90, R=150, T=90, B=150, r=10;
  switch(num) {
    case 1: tft.fillCircle(c, c, r, TFT_BLACK); break;
    case 2: tft.fillCircle(L, T, r, TFT_BLACK); tft.fillCircle(R, B, r, TFT_BLACK); break;
    case 3: tft.fillCircle(L, T, r, TFT_BLACK); tft.fillCircle(c, c, r, TFT_BLACK); tft.fillCircle(R, B, r, TFT_BLACK); break;
    case 4: tft.fillCircle(L, T, r, TFT_BLACK); tft.fillCircle(R, T, r, TFT_BLACK); tft.fillCircle(L, B, r, TFT_BLACK); tft.fillCircle(R, B, r, TFT_BLACK); break;
    case 5: tft.fillCircle(L, T, r, TFT_BLACK); tft.fillCircle(R, T, r, TFT_BLACK); tft.fillCircle(c, c, r, TFT_BLACK); tft.fillCircle(L, B, r, TFT_BLACK); tft.fillCircle(R, B, r, TFT_BLACK); break;
    case 6: tft.fillCircle(L, T, r, TFT_BLACK); tft.fillCircle(L, c, r, TFT_BLACK); tft.fillCircle(L, B, r, TFT_BLACK); tft.fillCircle(R, T, r, TFT_BLACK); tft.fillCircle(R, c, r, TFT_BLACK); tft.fillCircle(R, B, r, TFT_BLACK); break;
  }
}

void blinkEyes() {
  int xL=60, xR=180, y=120;
  tft.fillRect(xL-45, y-45, 90, 90, TFT_BLACK); tft.fillRect(xR-45, y-45, 90, 90, TFT_BLACK);
  tft.drawLine(xL-30, y, xL+30, y, TFT_WHITE); tft.drawLine(xR-30, y, xR+30, y, TFT_WHITE);
  delay(150);
}

void playTone(String type) {
  if (type=="START") { tone(PIN_BUZZER, 1000, 100); delay(150); tone(PIN_BUZZER, 2000, 200); }
  else if (type=="SWITCH") { tone(PIN_BUZZER, 2500, 50); }
  else if (type=="BEG") { tone(PIN_BUZZER, 1800, 100); delay(100); tone(PIN_BUZZER, 2200, 150); }
  else if (type=="HAPPY") { tone(PIN_BUZZER, 1000, 100); delay(100); tone(PIN_BUZZER, 2000, 100); delay(100); tone(PIN_BUZZER, 3000, 200); }
  else if (type=="DIZZY") { for(int i=0;i<3;i++){tone(PIN_BUZZER, 500, 50); delay(60); tone(PIN_BUZZER, 800, 50); delay(60);} }
  else if (type=="EAT") { tone(PIN_BUZZER, 500, 100); delay(150); tone(PIN_BUZZER, 600, 300); }
  else if (type=="ROLL") { for(int i=0;i<10;i++) {tone(PIN_BUZZER, random(500,1500), 20); delay(30);} }
  else if (type=="ALARM") { tone(PIN_BUZZER, 1500, 500); }
}

void playTwinkleStar() {
  int melody[] = { 262, 262, 392, 392, 440, 440, 392, 349, 349, 330, 330, 294, 294, 262 };
  int duration[] = { 4, 4, 4, 4, 4, 4, 2, 4, 4, 4, 4, 4, 4, 2 };
  for (int i = 0; i < 14; i++) {
    int noteDuration = 1000 / duration[i];
    tone(PIN_BUZZER, melody[i], noteDuration);
    delay(noteDuration * 1.3);
  }
}

void getWeather() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "http://api.openweathermap.org/data/2.5/weather?q=" + city + "," + countryCode + "&APPID=" + openWeatherKey + "&units=metric";
    http.begin(url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      String payload = http.getString();
      JsonDocument doc; deserializeJson(doc, payload);
      float temp = doc["main"]["temp"];
      tempMain = String(temp, 1);
    }
    http.end();
  }
}

void logicGame(float force) {
  if (gameWaiting) {
    tft.setTextColor(TFT_WHITE, TFT_BLACK); tft.setTextSize(2);
    if (nextGameIsDice) { tft.drawString("KOCOK", 90, 80); tft.drawString("DADU!", 95, 110); } 
    else { tft.drawString("TANYA &", 80, 80); tft.drawString("KOCOK!", 90, 110); }
    if (force > KNOCK_THRESHOLD) {
      gameWaiting = false; playTone("ROLL");
      if (nextGameIsDice) {
        for (int i=0; i<15; i++) { drawDiceFace(random(1,7)); delay(50 + i*10); }
        drawDiceFace(random(1,7));
      } else {
        tft.fillScreen(TFT_BLACK); tft.fillCircle(120, 120, 100, TFT_BLUE); delay(500); tft.fillCircle(120, 120, 100, TFT_BLACK);
        String answers[] = {"YA", "TIDAK", "MUNGKIN", "PASTI", "RAGU", "COBA LAGI"};
        tft.setTextColor(TFT_CYAN, TFT_BLACK); tft.setTextSize(3); tft.drawString(answers[random(0, 6)], 60, 110);
      }
      playTone("SWITCH"); delay(3000); gameWaiting = true; tft.fillScreen(TFT_BLACK);
    }
  }
}

void logicClock() {
  static unsigned long lastDraw = 0;
  if (millis() - lastDraw > 1000) {
    String jam = timeClient.getFormattedTime().substring(0, 5);
    tft.setTextColor(TFT_WHITE, TFT_BLACK); tft.setTextSize(5); tft.drawString(jam, 50, 60);
    tft.setTextSize(2); tft.setTextColor(TFT_CYAN, TFT_BLACK); tft.drawString(city, 75, 130);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK); tft.drawString(tempMain + " C", 90, 155);
    lastDraw = millis();
  }
}