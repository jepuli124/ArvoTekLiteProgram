#include <Wire.h>
#include <RTClib.h>

#define FEEDER_PIN  25
#define FOOD_SENSOR_PIN 34   // check that they are right

// ----------- USER INPUTS ----------------
int startHour = 8
int startMin = 0;
int endHour = 18
int endMin = 0;

float dailyAmountKg = 0.5;    // kg
float feedSpeedGps  = 20.0;   // g/s
int pulseLengthSec  = 2;      // seconds
int minBreakSec     = 10;     // seconds
//----------------------------------------

RTC_DS3231 rtc;

float fedToday = 0;
float fedYesterday = 0;
float fedTotal = 0;

bool feedingDoneToday = false;
DateTime lastFeedDate;

bool foodAvailable() {
  return digitalRead(FOOD_SENSOR_PIN) == HIGH;
}

int secondsFromMidnight(int h, int m) {
  return h * 3600 + m * 60;
}

void runFeeding(DateTime now) {

  int startSec = secondsFromMidnight(startHour, startMin);
  int endSec   = secondsFromMidnight(endHour, endMin);
  int nowSec   = secondsFromMidnight(now.hour(), now.minute());

  if (nowSec < startSec || nowSec > endSec) {
    Serial.println("WARNING: No time to feed");
    return;
  }

  if (!foodAvailable()) {
    Serial.println("WARNING: No food");
    return;
  }

  float dailyAmountG = dailyAmountKg * 1000.0;
  float foodPerPulse = feedSpeedGps * pulseLengthSec;
  int pulses = dailyAmountG / foodPerPulse;

  if (pulses <= 0) return;

  int totalWindow = endSec - startSec;
  int interval = totalWindow / pulses;

  for (int i = 0; i < pulses; i++) {
    digitalWrite(FEEDER_PIN, HIGH);
    delay(pulseLengthSec * 1000);
    digitalWrite(FEEDER_PIN, LOW);

    fedToday += foodPerPulse;
    fedTotal += foodPerPulse;

    Serial.print("Feed pulse ");
    Serial.print(i + 1);
    Serial.print(": ");
    Serial.print(foodPerPulse);
    Serial.println(" g");

    delay(max(interval, minBreakSec) * 1000);
  }

  feedingDoneToday = true;
}

void checkNewDay(DateTime now) {
  if (now.day() != lastFeedDate.day()) {
    fedYesterday = fedToday;
    fedToday = 0;
    feedingDoneToday = false;
    lastFeedDate = now;
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  pinMode(FEEDER_PIN, OUTPUT);
  pinMode(FOOD_SENSOR_PIN, INPUT);

  rtc.begin();
  lastFeedDate = rtc.now();
}


void loop() {
  DateTime now = rtc.now();

  checkNewDay(now);

  if (!feedingDoneToday) {
    runFeeding(now);
  }

  delay(60000); // Check once per minute
}

