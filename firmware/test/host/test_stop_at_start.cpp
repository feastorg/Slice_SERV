// A stop that is held at power-up, or comes in the last moment of the boot second. The
// rail gets a second to fall from the first loop pass on, and is reported if it does not.
#include <Arduino.h>
#include "check.h"
#include "../../SERV.ino"

static int run(int ms)
{
    while (ms--)
    {
        hostMs++;
        loop();
    }
    return 0;
}

int main()
{
    hostMs = 5000; // the bootloader may leave any time on the clock
    hostLevel[2] = LOW;
    hostAnalog[A6] = 522;
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    Serial.out.clear();
    run(1000);
    CHECK(!stopFailed && Serial.out.find("ERR") == std::string::npos);
    run(1);
    CHECK(stopFailed && Serial.out.find("ERR: STOP, rail still on\r\n") != std::string::npos);
    CHECK(pulse[0] == 0 && hostPulse[6] == 0);
    return checkReport("test_stop_at_start");
}
