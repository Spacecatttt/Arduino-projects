#include "secrets.h"
#include "time.h"

#include <vector>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

#include <Stepper.h>
#include <Adafruit_NeoPixel.h>

#define STEPPER_IN1 18
#define STEPPER_IN2 17
#define STEPPER_IN3 16
#define STEPPER_IN4 15
#define NUM_PIXELS 1
#define NEOPIXEL_PIN 48

#define BLYNK_PRINT Serial

// --- Time ---
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 3600;
const int daylightOffset_sec = 3600;

// -- Stepper ---
const int stepsPerRevolution = 2048;  // 360 degrees
const int stepsToMove = 1024;         // 180 degrees

// For 28BYJ-48 stepper motor with ULN2003 driver
// Pins entered in sequence IN1-IN3-IN2-IN4 for proper step sequence
Stepper myStepper(stepsPerRevolution, STEPPER_IN1, STEPPER_IN3, STEPPER_IN2, STEPPER_IN4);
Adafruit_NeoPixel pixels(NUM_PIXELS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

long scheduleTime1 = -1;
long scheduleTime2 = -1;
int lastFedMinute = -1;

String getCurrentTime() {
  struct tm timeinfo;
  // Wait for time to sync (crucial for first run)
  if (!getLocalTime(&timeinfo, 50)) {
    return "Time Syncing...";
  }
  char timeStringBuff[50];
  strftime(timeStringBuff, sizeof(timeStringBuff), "%d.%m %H:%M:%S", &timeinfo);
  return String(timeStringBuff);
}

std::vector<String> logs;

void addToLog(String msg) {
  String newLine = getCurrentTime() + " - " + msg;
  Serial.println(newLine);
  logs.push_back(newLine);

  if (logs.size() > 10) {
    logs.erase(logs.begin());
  }

  // Build final string
  String finalString = "";
  for (int i = logs.size() - 1; i >= 0; i--) {
    finalString += logs[i] + "\n";

    Blynk.virtualWrite(V0, finalString);
  }
}

void disableMotor() {
  digitalWrite(STEPPER_IN1, LOW);
  digitalWrite(STEPPER_IN2, LOW);
  digitalWrite(STEPPER_IN3, LOW);
  digitalWrite(STEPPER_IN4, LOW);
}

// Main function for feeding fishes
void feedFish() {
  addToLog("Starting feeding...");

  pixels.setPixelColor(0, pixels.Color(200, 0, 200));
  pixels.show();

  // Move stepper
  myStepper.step(stepsToMove);
  disableMotor();

  pixels.clear();
  pixels.show();
}

// Called automatically when connecting to the Blynk server
BLYNK_CONNECTED() {
  Blynk.syncVirtual(V2);
  Blynk.syncVirtual(V3);
}

BLYNK_WRITE(V1) {
  if (param.asInt() == 1) {
    feedFish();
  }
}

// Morning time setup
BLYNK_WRITE(V2) {
  TimeInputParam t(param);
  if (t.hasStartTime()) {
    scheduleTime1 = (t.getStartHour() * 3600) + (t.getStartMinute() * 60);
    addToLog("Morning time updated");
  } else {
    scheduleTime1 = -1;
  }
}

// Evening time setup
BLYNK_WRITE(V3) {
  TimeInputParam t(param);
  if (t.hasStartTime()) {
    scheduleTime2 = (t.getStartHour() * 3600) + (t.getStartMinute() * 60);
    addToLog("Evening time updated");
  } else {
    scheduleTime2 = -1;
  }
}

void setup() {
  Serial.begin(115200);

  // Stepper setup
  pinMode(STEPPER_IN1, OUTPUT);
  pinMode(STEPPER_IN2, OUTPUT);
  pinMode(STEPPER_IN3, OUTPUT);
  pinMode(STEPPER_IN4, OUTPUT);

  // LED Setup
  pixels.begin();
  pixels.clear();
  pixels.setBrightness(40);

  pixels.setPixelColor(0, pixels.Color(200, 0, 200));
  pixels.show();
  delay(1000);
  pixels.clear();
  pixels.show();

  // Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASSWORD);
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // Wait for time sync before first log
  Serial.print("Waiting for time");
  struct tm timeinfo;
  int retry = 0;
  while (!getLocalTime(&timeinfo) && retry < 10) {
    Serial.print(".");
    delay(500);
    retry++;
  }
  Serial.println();

  myStepper.setSpeed(10);  // Speed (rpm)
  addToLog("System Started");
}

void checkSchedule() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;

  long currentSecondsOfDay = (timeinfo.tm_hour * 3600) + (timeinfo.tm_min * 60);
  if (lastFedMinute == timeinfo.tm_min)
    return;

  bool trigger = false;
  if (scheduleTime1 != -1 && currentSecondsOfDay == scheduleTime1) {
    trigger = true;
  }
  if (scheduleTime2 != -1 && currentSecondsOfDay == scheduleTime2) {
    trigger = true;
  }

  if (trigger) {
    lastFedMinute = timeinfo.tm_min;
    feedFish();
  }
}

void loop() {
  Blynk.run();
  checkSchedule();
}