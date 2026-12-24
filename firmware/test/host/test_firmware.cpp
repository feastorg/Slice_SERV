// No pulses without a command: at power-up, during a stop, after it, and after
// lost servo power or serial bytes. Also the position limits, the pins and the watchdog.
#include <Arduino.h>
#include "check.h"
#include "../../SERV.ino"

static const int ESTOP = 2;

static bool pulses(int a, int b, int c, int d, int e)
{
    const int want[] = {a, b, c, d, e};
    for (int i = 0; i < 5; i++)
        if (hostPulse[6 + i] != want[i] || pulse[i] != want[i])
            return false;
    return true;
}
static bool none() { return pulses(0, 0, 0, 0, 0); }
static bool led(int r, int g, int b)
{
    return bsc_host_led_frame[0] == g && bsc_host_led_frame[1] == r && bsc_host_led_frame[2] == b;
}
static bool printed(const char *s) { return Serial.out.find(s) != std::string::npos; }
static void run(int ms)
{
    while (ms--)
    {
        hostMs++;
        loop();
    }
}
static std::string send(const char *s)
{
    Serial.out.clear();
    Serial.in += s;
    Serial.in += "\n";
    run(2); // one pass may print the state
    const size_t at = Serial.out.find("OK"), err = Serial.out.find("ERR");
    return at != std::string::npos ? Serial.out.substr(at) : err != std::string::npos ? Serial.out.substr(err) : "";
}
static bool refused(const char *s) { return send(s).compare(0, 4, "ERR:") == 0; }

static int disables;
static unsigned long enabledAt;
static void onDisable()
{
    disables++;
    CHECK(!hostWdtOn);
    CHECK(hostMode[ESTOP] == -1); // before anything else in setup()
}
static void onEnable() { enabledAt = hostMs; }

// A pulse on servo 1 that ends after a few reads of its pin.
static int pulseReads;
static void endPulse(uint8_t pin)
{
    if (pin == 6 && hostLevel[6] == HIGH && ++pulseReads == 5)
        hostLevel[6] = LOW;
}

static void boot(int level)
{
    hostLevel[ESTOP] = level;
    MCUSR = 1 << WDRF;
    hostWdtOn = true;
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
}

int main()
{
    hostOnWdtDisable = onDisable;
    hostOnWdtEnable = onEnable;
    // Released at power-up: no pulses, now or later.
    boot(HIGH);
    CHECK(disables == 1);
    hostOnWdtDisable = nullptr;
    CHECK(enabledAt >= 1000 && hostWdtOn && hostWdtTimeout == WDTO_250MS && hostWdtResets == 0);
    CHECK(printed("\r\nSERV ready. Reset: watchdog. No pulses, limits 1000-2000\r\n"));
    CHECK(hostMode[ESTOP] == INPUT);
    for (int pin = 6; pin <= 10; pin++)
        CHECK(hostMode[pin] == OUTPUT && hostLevel[pin] == LOW);
    run(5000);
    CHECK(none());
    CHECK(hostWdtResets == 5000);
    CHECK(led(0, 25, 0));
    CHECK(printed("ST estop:0 us:0,0,0,0,0 rail:0.00 ext:0\r\n"));

    // No servo power: refused, or the servo would jump when it returns.
    CHECK(send("SET 1 1100") == "ERR: RAIL\r\n");
    hostAnalog[A6] = 306;
    CHECK(send("SET 1 1100") == "ERR: RAIL\r\n");
    CHECK(none());
    hostAnalog[A6] = 522; // 5.10 V

    // Each servo on its own pin, and only the one named.
    CHECK(send("SET 1 1100") == "OK: servo 1 1100\r\n");
    CHECK(pulses(1100, 0, 0, 0, 0));
    send("SET 2 1200");
    send("SET 3 1300");
    send("SET 4 1400");
    send("SET 5 1600");
    CHECK(pulses(1100, 1200, 1300, 1400, 1600));
    CHECK(send("OFF 3") == "OK: off\r\n");
    CHECK(pulses(1100, 1200, 0, 1400, 1600));

    // The limits.
    CHECK(send("SET 1 1000") == "OK: servo 1 1000\r\n");
    CHECK(send("SET 1 2000") == "OK: servo 1 2000\r\n");
    CHECK(send("SET 1 2001") == "ERR: outside LIMIT\r\n");
    CHECK(send("SET 1 999") == "ERR: outside LIMIT\r\n");
    CHECK(send("LIMIT 1 500 2500") == "ERR: OFF first\r\n");
    send("OFF 1");
    CHECK(send("LIMIT 1 500 2500") == "OK: limit 1 500 2500\r\n");
    CHECK(send("SET 1 500") == "OK: servo 1 500\r\n");
    CHECK(send("SET 1 2500") == "OK: servo 1 2500\r\n");
    CHECK(refused("SET 2 2100")); // its own limits
    CHECK(pulses(2500, 1200, 0, 1400, 1600));

    // Anything else is refused and changes nothing.
    for (const char *bad : {"SET 0 1500", "SET 6 1500", "SET 1 499", "SET 1 2501", "SET 1 1500x", "SET 1 nan", "SET 1",
                            "SET 1 1500 1", "SET", "1500", "set 1 1500", "LIMIT 3 499 2000", "LIMIT 3 1000 2501",
                            "LIMIT 3 1600 1500", "LIMIT 3 1000", "OFF 0", "OFF 6", "OFF x", "OFF 1 2", "SET 1 1500 1 1 1",
                            "SET 1 000000000000000001500"})
        CHECK(refused(bad));
    CHECK(pulses(2500, 1200, 0, 1400, 1600));
    CHECK(lowest[2] == 1000 && highest[2] == 2000);
    CHECK(send("").empty());

    // A pulse is not cut short, and none is left HIGH.
    hostOnDigitalRead = endPulse;
    hostLevel[6] = HIGH;
    send("OFF 1");
    CHECK(pulseReads == 5 && !Servo::hostDetachedHigh);
    CHECK(pulses(0, 1200, 0, 1400, 1600));
    CHECK(send("OFF") == "OK: off\r\n");
    CHECK(none());

    // One LOW sample stops them all, also while a line goes out.
    send("SET 1 1500");
    send("SET 5 1500");
    Serial.room = 0;
    hostLevel[ESTOP] = LOW;
    run(1);
    CHECK(none());
    CHECK(led(50, 0, 0));
    Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
    CHECK(send("SET 1 1500") == "ERR: ESTOP\r\n");
    run(1000);
    CHECK(printed("ST estop:1 "));
    CHECK(none());
    // Release brings nothing back, and takes 25 ms.
    hostLevel[ESTOP] = HIGH;
    run(20);
    CHECK(send("SET 1 1500") == "ERR: ESTOP\r\n");
    run(5000);
    CHECK(none());
    CHECK(led(0, 25, 0));
    // Then only the servo that gets a new command moves.
    CHECK(send("SET 5 1500") == "OK: servo 5 1500\r\n");
    CHECK(pulses(0, 0, 0, 0, 1500));

    // A dip in the servo rail, as when the source changes, is let pass. A longer
    // one stops the pulses, and nothing comes back with the power.
    hostAnalog[A6] = 0;
    run(99);
    hostAnalog[A6] = 307;
    run(1);
    hostAnalog[A6] = 306;
    Serial.out.clear();
    run(99);
    CHECK(pulses(0, 0, 0, 0, 1500));
    run(1);
    CHECK(none());
    CHECK(printed("ERR: RAIL, pulses off\r\n"));
    CHECK(led(50, 16, 0));
    hostAnalog[A6] = 522;
    run(5000);
    CHECK(none());
    CHECK(send("SET 5 1500") == "OK: servo 5 1500\r\n");
    run(1);
    CHECK(led(0, 25, 0));

    // 62 bytes waiting are safe. 63 fill the buffer, so bytes may be lost: the
    // pulses stop and nothing in hand or waiting is used.
    Serial.in = std::string(61, ' ') + "\n";
    run(2);
    CHECK(pulses(0, 0, 0, 0, 1500));
    Serial.in = "SET 2 1"; // half a line in hand
    run(2);
    Serial.out.clear();
    Serial.in = "SET 1 1500\nSET 3 1500\n" + std::string(41, '\n');
    CHECK(Serial.in.size() == 63);
    Serial.room = 0; // and it is seen while commands wait for a line to go out
    run(1);
    Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
    CHECK(none());
    CHECK(printed("ERR: OVERRUN, pulses off\r\n"));
    CHECK(Serial.in.empty());
    CHECK(led(50, 16, 0));
    // Nothing is taken until the line has been idle for 100 ms.
    for (int i = 0; i < 5; i++)
    {
        Serial.in = "SET 1 1500\n";
        run(99);
    }
    CHECK(none());
    CHECK(!printed("OK"));
    run(2);
    CHECK(refused("500")); // the rest of the half line
    CHECK(none());
    CHECK(send("SET 2 1500") == "OK: servo 2 1500\r\n");
    run(1);
    CHECK(led(0, 25, 0));

    // Two lines at once are two commands, one per pass.
    Serial.in = "OFF 2\nSET 3 1500\n";
    hostMs++;
    loop();
    if (pulse[1]) // that pass printed the state
        loop();
    CHECK(none() && Serial.in == "SET 3 1500\n");
    run(2);
    CHECK(pulses(0, 0, 1500, 0, 0));

    // The state, and its longest line.
    hostAnalog[A7] = 1000;
    Serial.out.clear();
    run(5000);
    int lines = 0;
    for (char c : Serial.out)
        lines += c == '\n';
    CHECK(lines == 5);
    CHECK(printed("ST estop:0 us:0,0,1500,0,0 rail:5.10 ext:1\r\n"));
    for (int i = 0; i < 5; i++)
        pulse[i] = 2500;
    hostAnalog[A6] = 1023;
    Serial.out.clear();
    printState();
    CHECK(Serial.out.size() <= 63);

    // Held at power-up.
    for (int i = 0; i < 5; i++)
        servo[i].detach(), pulse[i] = 0;
    boot(LOW);
    run(1);
    CHECK(led(50, 0, 0));
    CHECK(send("SET 1 1500") == "ERR: ESTOP\r\n");
    CHECK(none());
    return checkReport("test_firmware");
}
