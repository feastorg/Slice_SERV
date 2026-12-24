// Host stand-in for the Servo library: which pins get pulses, and how long.
// As in the library, detach() leaves the pin as it is.
#pragma once
#include <Arduino.h>
inline int hostPulse[22]; // us, 0 = no pulses on this pin
class Servo
{
public:
    void attach(int pin, int lo, int hi)
    {
        pin_ = pin;
        lo_ = lo;
        hi_ = hi;
        hostPulse[pin] = 1500;
    }
    void writeMicroseconds(int us) { hostPulse[pin_] = constrain(us, lo_, hi_); }
    bool attached() { return pin_ >= 0; }
    void detach()
    {
        hostPulse[pin_] = 0;
        hostDetachedHigh |= hostLevel[pin_] == HIGH;
        pin_ = -1;
    }
    static inline bool hostDetachedHigh = false; // a pulse was cut short

private:
    int pin_ = -1, lo_ = 0, hi_ = 0;
};
