# Automatic Fish Feeder Script

An automatic fish feeder system built for **ESP32** board, controlled via **Blynk IoT platform**, using a **28BYJ-48 stepper motor** for precise food dispensing.

## Features

1. **Feeding Status Logging** - Displays the last time fish were fed
2. **Adjustable Feeding Interval** - Ability to change the time interval between feedings
3. **Manual Feeding Button** - Button to run the motor on demand

## Configuration

### secrets.h File

Create a `secrets.h` file in your project directory with your credentials:
```cpp
// secrets.h
#ifndef SECRETS_H
#define SECRETS_H

// Blynk credentials
#define BLYNK_TEMPLATE_ID "YourTemplateID"
#define BLYNK_TEMPLATE_NAME "YourTemplateName"
#define BLYNK_AUTH_TOKEN "YourAuthToken"

// WiFi credentials
#define WIFI_SSID "YourWiFiName"
#define WIFI_PASSWORD "YourWiFiPassword"

#endif
```

**How to get Blynk credentials:**
1. Create a new template in [Blynk Console](https://blynk.cloud/)
2. Copy the Template ID and Template Name
3. Create a new device and copy the Auth Token

## Blynk Integration

The system uses Blynk for remote control with the following virtual pins:

- **V1** - Value Display (shows last feeding time/status)
- **V2** - Number Input (set feeding interval in hours)
- **V3** - Button (manual feeding trigger)

## Time Zone Configuration

The time is currently set to **UTC+1**. You can adjust the timezone by changing the following constants:
```cpp
const long gmtOffset_sec = 3600;
```

**Timezone values:**
- `0` - UTC+0
- `3600` - UTC+1
- `7200` - UTC+2
- etc.

### Daylight Saving Time
```cpp
const int daylightOffset_sec = 3600;
```

This adds a 1-hour offset for summer time (daylight saving time). Set to `0` if DST is not needed.
