#include <Arduino.h>

struct Config
{
  static constexpr uint8_t LED_PIN = 16;
  static constexpr uint8_t BUTTON_PIN = 17;
  static constexpr uint16_t BLINK_MS = 500;
  static constexpr uint8_t DEBOUNCE_MS = 50;
  static constexpr uint32_t SERIAL_BAUD = 115200;
  static constexpr uint16_t REPORT_INTERVAL = 1000;
};

enum class LedState : uint8_t { Off, On };
enum class LedMode : uint8_t { Blink, AlwaysOn, AlwaysOff };

class Led
{
private:
  const uint8_t m_pin;
  LedState m_state;
  LedMode m_mode;

public:
  explicit constexpr Led(uint8_t pin)
      : m_pin(pin), m_state(LedState::Off), m_mode(LedMode::Blink)
  {
  }

  void init()
  {
    pinMode(m_pin, OUTPUT);
    set(LedState::Off);
  }

  void set(LedState state)
  {
    m_state = state;
    if (m_state == LedState::On)
    {
      digitalWrite(m_pin, HIGH);
    }
    else
    {
      digitalWrite(m_pin, LOW);
    }
  }

  void toggle()
  {
    if (m_mode != LedMode::Blink)
    {
      return;
    }

    if (m_state == LedState::On)
    {
      set(LedState::Off);
    }
    else
    {
      set(LedState::On);
    }
  }

  void nextMode()
  {
    switch (m_mode)
    {
      case LedMode::Blink:
        m_mode = LedMode::AlwaysOn;
        set(LedState::On);
        break;
      case LedMode::AlwaysOn:
        m_mode = LedMode::AlwaysOff;
        set(LedState::Off);
        break;
      case LedMode::AlwaysOff:
        m_mode = LedMode::Blink;
        break;
    }
  }
};

Led led(Config::LED_PIN);
volatile bool buttonPressed = false;

// CHANGE signals either edge. The loop confirms a stable press.
void IRAM_ATTR onButtonPress()
{
  buttonPressed = true;
}

void setup()
{
  Serial.begin(Config::SERIAL_BAUD);
  led.init();
  pinMode(Config::BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(Config::BUTTON_PIN), onButtonPress, CHANGE);
}

void loop()
{
  static uint32_t lastDebounceTime = 0;
  static bool stableButtonState = HIGH;
  static bool lastButtonState = HIGH;
  static uint32_t lastBlinkTime = 0;
  static uint16_t iterationCount = 0;
  static uint32_t totalTime = 0;
  static uint32_t minTime = UINT32_MAX;
  static uint32_t maxTime = 0;

  uint32_t startTime = micros();
  uint32_t currentMillis = millis();

  if (buttonPressed)
  {
    buttonPressed = false;
    lastButtonState = digitalRead(Config::BUTTON_PIN);
    lastDebounceTime = currentMillis;
  }

  if (currentMillis - lastDebounceTime >= Config::DEBOUNCE_MS &&
      lastButtonState != stableButtonState)
  {
    stableButtonState = lastButtonState;
    if (stableButtonState == LOW)
    {
      lastBlinkTime = currentMillis;
      led.nextMode();
      Serial.printf("Button pressed! Time: %lu ms\n",
                    static_cast<unsigned long>(currentMillis));
    }
  }

  if (currentMillis - lastBlinkTime >= Config::BLINK_MS)
  {
    led.toggle();
    lastBlinkTime = currentMillis;
  }

  // Measure the application logic before aggregating and printing statistics.
  uint32_t duration = micros() - startTime;
  totalTime += duration;
  iterationCount++;
  if (duration < minTime)
  {
    minTime = duration;
  }
  if (duration > maxTime)
  {
    maxTime = duration;
  }

  if (iterationCount >= Config::REPORT_INTERVAL)
  {
    float averageTime = static_cast<float>(totalTime) / iterationCount;
    Serial.printf("Average loop time: %.2f us, Min loop time: %lu us, Max loop time: %lu us\n",
                  averageTime, static_cast<unsigned long>(minTime),
                  static_cast<unsigned long>(maxTime));
    iterationCount = 0;
    totalTime = 0;
    minTime = UINT32_MAX;
    maxTime = 0;
  }
}