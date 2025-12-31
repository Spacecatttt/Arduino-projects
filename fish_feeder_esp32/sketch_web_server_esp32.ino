#include "secrets.h"
#include "time.h"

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

unsigned long lastMoveTime = 0;
long interval_ms = 43200000; // 12 hours by default
bool isFeeding = false;

// For 28BYJ-48 stepper motor with ULN2003 driver
// Pins entered in sequence IN1-IN3-IN2-IN4 for proper step sequence
Stepper myStepper(stepsPerRevolution, STEPPER_IN1,STEPPER_IN3, STEPPER_IN2,  STEPPER_IN4);
Adafruit_NeoPixel pixels(NUM_PIXELS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);


void disableMotor() {
  digitalWrite(STEPPER_IN1, LOW);
  digitalWrite(STEPPER_IN2, LOW);
  digitalWrite(STEPPER_IN3, LOW);
  digitalWrite(STEPPER_IN4, LOW);
}

String getCurrentTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "Time Error";
  }
  char timeStringBuff[50];
  strftime(timeStringBuff, sizeof(timeStringBuff), "%d.%m %H:%M:%S", &timeinfo);
  return String(timeStringBuff);
}

// Main function for feeding fishes
void feedFish() {
  if (isFeeding)
    return;
  isFeeding = true;

  Serial.println("Starting feeding...");

  pixels.setPixelColor(0, pixels.Color(200, 0, 200));
  pixels.show();

  // Move stepper
  myStepper.step(stepsToMove);
  disableMotor();

  lastMoveTime = millis();

  String logMsg = "Feeded: " + getCurrentTime();
  Blynk.virtualWrite(V1, logMsg);
  Serial.println(logMsg);

  pixels.clear();
  pixels.show();

  isFeeding = false;
}

BLYNK_WRITE(V2) {
  int hours = param.asInt(); 
  
  if (hours < 1) hours = 1; 
  
  interval_ms = (long)hours * 3600 * 1000; 
  
  String msg = "Interval: " + String(hours) + " hours";
  Blynk.virtualWrite(V1, msg); 
}

// Manual feeding at the push of a button
BLYNK_WRITE(V3) {
  int btnState = param.asInt();
  if (btnState == 1) {
    feedFish();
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

  myStepper.setSpeed(10);

  Blynk.virtualWrite(V1, "The system is running");
}


void loop() {
  Blynk.run();

  if (millis() - lastMoveTime >= interval_ms) {
    feedFish();
  }
}
