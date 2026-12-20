#include <Arduino.h>

const int LDR_PIN = 4;
const int RELAY_PIN = 15;
const int THRESHOLD_DARK_RAW = 700;
const int THRESHOLD_LIGHT_RAW = 1200;
const int LOOP_PERIOD_MS = 100;
const int SERIAL_BAUD = 115200;
bool lightOn = false;
int readLightRaw()
{
  int raw = analogRead(LDR_PIN);
  return raw;
}
bool decideLamp(int raw, bool isOn)
{

  if (raw < THRESHOLD_DARK_RAW)
  {
    return true;
  }
  else if (raw > THRESHOLD_LIGHT_RAW)
  {
    return false;
  }
  return isOn;
}
void setLamp(bool isOn)
{
  if (isOn)
  {
    digitalWrite(RELAY_PIN, HIGH);
  }
  else
  {
    digitalWrite(RELAY_PIN, LOW);
  }
}
void logChange(int raw, bool isOn)
{
  Serial.print("Raw: ");
  Serial.print(raw);
  Serial.print(", Lamp is ");
  Serial.println(isOn ? "ON" : "OFF");
}

void setup()
{
  Serial.begin(SERIAL_BAUD);
  pinMode(RELAY_PIN, OUTPUT);
  setLamp(lightOn);
}

void loop()
{
  
  int raw = readLightRaw();
  bool newLightOn = decideLamp(raw, lightOn);
  if (newLightOn != lightOn)
  {
    lightOn = newLightOn;
    setLamp(lightOn);
    logChange(raw, lightOn);
  }
  delay(LOOP_PERIOD_MS);
}