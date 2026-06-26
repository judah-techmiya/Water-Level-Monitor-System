#define BLYNK_TEMPLATE_ID "TMPL3T0AvrO3B"
#define BLYNK_TEMPLATE_NAME "IOT BASED WATER LEVEL MONITORING SYSTEM"
#define BLYNK_AUTH_TOKEN "_NU0qtdt4baK5XBTyYfx2LvKKFTYZTjJ"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include "Adafruit_VL53L0X.h"

char ssid[] = "Niroop";
char pass[] = "12345678";

Adafruit_VL53L0X lox;

// L298N
#define ENA 18
#define IN1 19
#define IN2 23

// LEDs
#define PUMP_LED 15
#define LOW_LED 13
#define MID_LED 12
#define FULL_LED 14

// Flow Sensor
#define FLOW_SENSOR 34

volatile uint32_t pulseCount = 0;

int levelPercent = 0;
int pumpPWM = 0;
float flowRate = 0;

bool manualPump = false;

unsigned long lastUpdate = 0;

void IRAM_ATTR pulseCounter()
{
pulseCount++;
}

// Manual Pump Switch (V5)
BLYNK_WRITE(V5)
{
manualPump = param.asInt();

Serial.println();
Serial.println("================================");

if(manualPump)
Serial.println("BLYNK MANUAL PUMP : ON");
else
Serial.println("BLYNK MANUAL PUMP : OFF");

Serial.println("================================");
}

void setup()
{
Serial.begin(115200);

Wire.begin(21, 22);

Serial.println();
Serial.println("================================");
Serial.println("Water Level Monitoring System");
Serial.println("================================");

if (!lox.begin())
{
Serial.println("VL53L0X NOT FOUND!");
while (1);
}

Serial.println("VL53L0X FOUND");

pinMode(PUMP_LED, OUTPUT);
pinMode(LOW_LED, OUTPUT);
pinMode(MID_LED, OUTPUT);
pinMode(FULL_LED, OUTPUT);

pinMode(IN1, OUTPUT);
pinMode(IN2, OUTPUT);

digitalWrite(IN1, HIGH);
digitalWrite(IN2, LOW);

pinMode(FLOW_SENSOR, INPUT_PULLUP);

attachInterrupt(
digitalPinToInterrupt(FLOW_SENSOR),
pulseCounter,
FALLING);

// PWM Setup
ledcSetup(0, 5000, 8);
ledcAttachPin(ENA, 0);

Serial.println("Connecting WiFi and Blynk...");

Blynk.begin(
BLYNK_AUTH_TOKEN,
ssid,
pass);

Serial.println("WiFi Connected");
Serial.print("IP Address : ");
Serial.println(WiFi.localIP());

Serial.println("Blynk Connected");
Serial.println("System Ready");
}

void updateSystem()
{
VL53L0X_RangingMeasurementData_t measure;

lox.rangingTest(&measure, false);

if (measure.RangeStatus == 4)
{
Serial.println("VL53L0X OUT OF RANGE");
return;
}

int distance = measure.RangeMilliMeter;

// Tank Calibration
// Empty = 209 mm
// Full = 57 mm

levelPercent =
((209 - distance) * 100) /
(209 - 57);

if (levelPercent < 0)
levelPercent = 0;

if (levelPercent > 100)
levelPercent = 100;

// Pump Control

if(manualPump)
{
pumpPWM = 255;
}
else
{
if (levelPercent < 30)
pumpPWM = 255;
else if (levelPercent < 60)
pumpPWM = 255;
else if (levelPercent < 85)
pumpPWM = 255;
else if (levelPercent < 95)
pumpPWM = 255;
else
pumpPWM = 0;
}

ledcWrite(0, pumpPWM);

bool pumpStatus = (pumpPWM > 0);

digitalWrite(PUMP_LED, pumpStatus);

bool lowStatus = (levelPercent >= 20);
bool midStatus = (levelPercent >= 60);
bool fullStatus = (levelPercent >= 95);

digitalWrite(LOW_LED, lowStatus);
digitalWrite(MID_LED, midStatus);
digitalWrite(FULL_LED, fullStatus);

// Flow Rate

flowRate = pulseCount / 7.5;
pulseCount = 0;

// Blynk Updates

Blynk.virtualWrite(V0, levelPercent);
Blynk.virtualWrite(V1, flowRate);
Blynk.virtualWrite(V2, pumpPWM);
Blynk.virtualWrite(V3, distance);
Blynk.virtualWrite(V4, pumpStatus);

// Serial Monitor

Serial.println();
Serial.println("================================");

Serial.print("Distance      : ");
Serial.print(distance);
Serial.println(" mm");

Serial.print("Level         : ");
Serial.print(levelPercent);
Serial.println(" %");

Serial.print("Flow Rate     : ");
Serial.print(flowRate);
Serial.println(" L/min");

Serial.print("Pump PWM      : ");
Serial.println(pumpPWM);

Serial.print("Pump Status   : ");
Serial.println(pumpStatus ? "ON" : "OFF");

Serial.print("Low LED       : ");
Serial.println(lowStatus ? "ON" : "OFF");

Serial.print("Mid LED       : ");
Serial.println(midStatus ? "ON" : "OFF");

Serial.print("Full LED      : ");
Serial.println(fullStatus ? "ON" : "OFF");

Serial.print("WiFi Status   : ");
Serial.println(
WiFi.status() == WL_CONNECTED ?
"CONNECTED" :
"DISCONNECTED");

Serial.print("Blynk Status  : ");
Serial.println(
Blynk.connected() ?
"CONNECTED" :
"DISCONNECTED");

Serial.print("Manual Pump   : ");
Serial.println(
manualPump ?
"ON" :
"OFF");

Serial.println("================================");
}

void loop()
{
Blynk.run();

if (millis() - lastUpdate >= 1000)
{
lastUpdate = millis();
updateSystem();
}
}