#include <Arduino.h>

struct AppConfig{
    static constexpr int pin = 4;
    static constexpr uint32_t milisec = 500;
    static constexpr uint32_t loopReportCount = 1000;
    static constexpr int buttonPin = 5;
    static constexpr uint32_t debounce = 50;
};

enum class LedState
{
    Off,
    On
};

enum class LedMode
{
    Blinking,
    AlwaysOn,
    AlwaysOff
};

class Led
{
    private:
    int pin_;
    LedState state_;

    public:
    Led(int pin) : pin_(pin), state_(LedState::Off) { }

    void set(LedState state)
    {
        state_ = state;
        digitalWrite(pin_, (state_ == LedState::On) ? HIGH : LOW);
    }

    void init()
    {
        pinMode(pin_, OUTPUT);
        set(LedState::Off);
    }

    LedState state() const { return state_; }
};

Led led(AppConfig::pin);

volatile bool buttonPressed = false;

void IRAM_ATTR onButtonInterrupt()
{
    buttonPressed = true;
}

void setup()
{
    led.init();
    pinMode(AppConfig::buttonPin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(AppConfig::buttonPin), onButtonInterrupt, FALLING);
    Serial.begin(115200);
}

void loop()
{
    uint32_t startUs = micros();
    uint32_t now = millis();
    static uint32_t lastMs = 0;
    static LedMode mode = LedMode::Blinking;
    static uint32_t lastDebounceMs = 0;

    if (buttonPressed)
    {
        buttonPressed = false;

        if(now - lastDebounceMs >= AppConfig::debounce)
        {
            lastDebounceMs = now;

            if(mode == LedMode::Blinking)
            {
                mode = LedMode::AlwaysOn;
                led.set(LedState::On);
            } 
            else if (mode == LedMode::AlwaysOn)
            {
                mode = LedMode::AlwaysOff;
                led.set(LedState::Off);
            } 
            else
            {
                mode = LedMode::Blinking;
                lastMs = now;
            }
        }
    }

    if (mode == LedMode::Blinking && (now - lastMs >= AppConfig::milisec)) 
    {
            lastMs = now;

            if(led.state() == LedState::On)
                led.set(LedState::Off);
            else
                led.set(LedState::On);
    }

    uint32_t durationUs = micros() - startUs;

    static uint32_t iterCount = 0;
    static uint32_t totalUs = 0;
    iterCount++;
    totalUs += durationUs;

    if(iterCount >= AppConfig::loopReportCount)
    {
        Serial.println(totalUs / iterCount);
        iterCount = 0;
        totalUs = 0;
    }
}