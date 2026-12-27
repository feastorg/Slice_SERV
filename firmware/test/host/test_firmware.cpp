// No pulses without a command: at power-up, during a stop, after it, and after
// lost servo power or serial bytes. A stop that leaves the rail on is reported. Also the
// position limits, the pins and the watchdog.
#include <vector> // before the macros of Arduino.h
#include <Arduino.h>
#include "check.h"
#include "late_byte.h"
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

static int count(const char *s)
{
    int n = 0;
    for (size_t at = 0; (at = Serial.out.find(s, at)) != std::string::npos; at++)
        n++;
    return n;
}
static const char *const STOP_ERR = "ERR: STOP, rail still on\r\n";
// The rail as a good board has it after a stop: from 9.4 V under 3 V in 74 ms, and then
// for long at 2.6 V, all read by a Nano on USB with 4.3 V. ms counts from the stop.
static int goodRail(int ms) { return ms < 74 ? 1023 - ms * 9 : 309; }
static void press(int ms, int (*rail)(int))
{
    hostLevel[ESTOP] = LOW;
    for (int i = 0; i < ms; i++)
    {
        hostAnalog[A6] = rail(i);
        run(1);
    }
}
static void release(int rail = 522)
{
    hostLevel[ESTOP] = HIGH;
    hostAnalog[A6] = rail;
    run(30);
}
// Runs in a fault and says whether the LED was red and amber in turn, half the time each.
static bool blinks()
{
    int red = 0, amber = 0, changes = 0;
    bool was = led(50, 0, 0);
    for (int i = 0; i < 5120; i++)
    {
        run(1);
        const bool is = led(50, 0, 0);
        red += is;
        amber += led(50, 16, 0);
        changes += is != was;
        was = is;
    }
    return red == 2560 && amber == 2560 && changes == 20;
}

// A stop that leaves the servo rail on.
static void stopCheck()
{
    hostAnalog[A7] = 0;
    const auto up = [](int) { return 522; };
    // A good board, for as long as the stop lasts, and any number of times.
    for (int ms : {10, 80, 999, 1001, 60000})
    {
        CHECK(send("SET 1 1500") == "OK: servo 1 1500\r\n");
        Serial.out.clear();
        press(ms, goodRail);
        CHECK(!printed("ERR") && !printed("fault") && !stopFailed && none() && led(50, 0, 0));
        release();
        CHECK(!printed("ERR") && !printed("fault") && led(0, 25, 0));
    }
    // Nor does a stop that ends within the second count, or a line that chatters: the
    // hardware lets the rail back at each HIGH.
    for (int i = 0; i < 5; i++)
    {
        press(999, up);
        hostLevel[ESTOP] = HIGH;
        run(i < 3 ? 1 : 30);
    }
    CHECK(!printed("ERR: STOP") && !stopFailed);
    // Up to the limit it is off.
    press(5000, [](int) { return 357; });
    CHECK(!printed("ERR: STOP"));
    // One reading under the limit starts the second again.
    press(1999, [](int ms) { return ms == 999 ? 357 : 358; });
    CHECK(!printed("ERR: STOP"));
    run(1);
    CHECK(count(STOP_ERR) == 1 && stopFailed);
    // Without a stop the rail may be on for ever.
    release(0);
    run(200);
    release();
    CHECK(send("SET 1 1500") == "OK: servo 1 1500\r\n");
    Serial.out.clear();
    run(3600000);
    CHECK(!printed("ERR") && !printed("fault") && pulses(1500, 0, 0, 0, 0) && led(0, 25, 0));

    // It stays on: reported once, after a second, also while a line goes out.
    Serial.out.clear();
    Serial.room = 0;
    press(999, up);
    CHECK(!printed("ERR"));
    run(1);
    CHECK(Serial.out == STOP_ERR && none());
    Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
    CHECK(blinks());
    const int fed = hostWdtResets; // a reset would forget the fault
    run(100);
    CHECK(hostWdtResets == fed + 100);
    run(1000);
    CHECK(count("ERR:") == 1);
    CHECK(printed("ST estop:1 us:0,0,0,0,0 rail:5.10 ext:0 fault:stop\r\n"));
    CHECK(send("SET 1 1500") == "ERR: ESTOP\r\n");

    // The release brings nothing back, though the rail is as it should be then.
    Serial.out.clear();
    release();
    run(5000);
    CHECK(led(50, 16, 0) && none());
    CHECK(count("ERR:") == 0 && printed("ST estop:0 us:0,0,0,0,0 rail:5.10 ext:0 fault:stop\r\n"));
    CHECK(send("SET 1 1500") == "ERR: STOP, rail has not been off since\r\n" && none());
    CHECK(send("OFF") == "OK: off\r\n" && stopFailed);
    CHECK(send("LIMIT 2 1000 2000") == "OK: limit 2 1000 2000\r\n");
    // Another stop does not report it again.
    press(3000, up);
    CHECK(!printed("ERR"));
    release();
    // Only a rail that has been off does: not a dip, nor one that is not low enough.
    hostAnalog[A6] = 332;
    run(5000);
    hostAnalog[A6] = 331;
    run(99);
    hostAnalog[A6] = 332;
    run(1);
    hostAnalog[A6] = 0;
    run(90);
    CHECK(stopFailed && send("SET 1 1500") != "OK: servo 1 1500\r\n");
    hostAnalog[A6] = 522;
    run(5);
    CHECK(send("SET 1 1500") == "ERR: STOP, rail has not been off since\r\n");
    // A line begun in the fault does not run after it.
    Serial.in = "SET 1 15";
    run(2);
    Serial.out.clear();
    hostAnalog[A6] = 331;
    run(101);
    CHECK(!stopFailed && !printed("ERR"));
    Serial.in = "00\n";
    run(2);
    CHECK(printed("ERR: STALE") && none());
    CHECK(led(50, 16, 0)); // amber until a SET
    hostAnalog[A6] = 0;
    CHECK(send("SET 1 1500") == "ERR: RAIL\r\n");
    hostAnalog[A6] = 522;
    run(1000);
    CHECK(none() && led(50, 16, 0));
    CHECK(send("SET 1 1500") == "OK: servo 1 1500\r\n");
    Serial.out.clear();
    run(1000);
    CHECK(led(0, 25, 0) && printed("ST estop:0 us:1500,0,0,0,0 rail:5.10 ext:0\r\n"));

    // Off while the stop is still held, as when the external supply is switched off: red
    // again, amber after the release, and the next stop is checked anew.
    press(1001, up);
    CHECK(count(STOP_ERR) == 1);
    hostAnalog[A6] = 300;
    run(101);
    CHECK(!stopFailed && led(50, 0, 0));
    run(600);
    CHECK(led(50, 0, 0) && send("SET 1 1500") == "ERR: ESTOP\r\n");
    release();
    CHECK(led(50, 16, 0) && none());
    CHECK(send("SET 1 1500") == "OK: servo 1 1500\r\n");
    press(1001, up);
    CHECK(count(STOP_ERR) == 1 && stopFailed);
    CHECK(!printed("ERR: RAIL"));

    // The time off counts from the last reading that was on, also right after the report.
    hostAnalog[A6] = 0;
    run(200);
    release();
    Serial.out.clear();
    press(1000, up);
    CHECK(count(STOP_ERR) == 1 && stopFailed);
    hostAnalog[A6] = 0;
    run(99);
    CHECK(stopFailed);
    run(1);
    CHECK(!stopFailed);

    // Lost servo power without a stop is still that, and no more.
    release();
    CHECK(send("SET 1 1500") == "OK: servo 1 1500\r\n");
    Serial.out.clear();
    hostAnalog[A6] = 0;
    run(5000);
    CHECK(count("ERR:") == 1 && printed("ERR: RAIL, pulses off\r\n") && !printed("fault"));
    hostAnalog[A6] = 522;
    run(1);
    CHECK(send("SET 1 1500") == "OK: servo 1 1500\r\n");
    send("OFF");
}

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
    run(1);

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
    hostAnalog[A6] = 266; // 2.6 V
    run(1000);
    CHECK(printed("ST estop:1 "));
    CHECK(none());
    hostAnalog[A6] = 522;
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

    stopCheck();
    send("SET 5 1500");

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

    // A stop that ends while bytes are still being dropped does not make the first
    // line after them an old one.
    for (int hold = 0; hold < 2; hold++) // the e-stop, then the servo rail
    {
        Serial.in = std::string(63, 'x');
        hostLevel[ESTOP] = hold == 0 ? LOW : HIGH;
        hostAnalog[A6] = hold == 0 ? 522 : 0;
        run(200);
        Serial.in = std::string(63, 'x');
        run(50);
        hostLevel[ESTOP] = HIGH;
        hostAnalog[A6] = 522;
        for (int i = 0; i < 60; i++) // they still come in when it ends
        {
            Serial.in += "SET 1 1500\n";
            run(1);
        }
        run(150);
        CHECK(none());
        CHECK(send("SET 2 1500") == "OK: servo 2 1500\r\n");
        CHECK(pulses(0, 1500, 0, 0, 0));
        send("OFF");
    }

    // A line that was begun before a stop, or during one, does not run after it,
    // whether the sketch has read it or it still waits in the receive buffer.
    // One begun after the release does.
    send("OFF");
    struct { const char *before, *during, *after; } split[] = {
        {"SET 1 15", "", "00\n"}, {"", "SET 1 15", "00\n"}, {"SET 1", " 1", "500\n"}, {"SET 1 1500", "", "\n"}};
    for (int hold = 0; hold < 2; hold++) // the e-stop, then the servo rail
        for (int unread = 0; unread < 2; unread++)
            for (const auto &l : split)
            {
                const auto stop = [&](bool on) {
                    if (hold == 0)
                        hostLevel[ESTOP] = on ? LOW : HIGH;
                    else
                        hostAnalog[A6] = on ? 0 : 522;
                };
                CHECK(send("SET 5 1500") == "OK: servo 5 1500\r\n");
                Serial.out.clear();
                Serial.room = unread ? 0 : SERIAL_TX_BUFFER_SIZE - 1;
                Serial.in += l.before;
                run(2);
                stop(true);
                run(200);
                CHECK(none());
                Serial.in += l.during;
                run(2);
                stop(false);
                run(200);
                Serial.in += l.after;
                run(1);
                Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
                run(3);
                CHECK(none());
                CHECK(printed("ERR: STALE, send it again\r\n") && !printed("OK"));
                CHECK(send("SET 1 1500") == "OK: servo 1 1500\r\n");
                send("OFF");
            }
    // Whole lines that waited through the release, and one that came after it.
    Serial.room = 0;
    hostLevel[ESTOP] = LOW;
    run(1);
    Serial.in = "SET 1 1500\nSET 2 1500\nSET 3 15";
    hostLevel[ESTOP] = HIGH;
    run(30);
    Serial.in += "00\nSET 4 1500\n";
    Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
    run(6);
    CHECK(pulses(0, 0, 0, 1500, 0));

    // An OFF counts whatever is before it in its line, a cut one or too much, and a zero
    // byte does not hide it. With more text behind it, it does nothing.
    struct { std::string off; int s1, s5; } ends[] = {
        {"OFF", 0, 0}, {" off \r", 0, 0}, {"OFF 1", 0, 1500}, {"Off  5 ", 1500, 0}, {std::string("OFF\0", 4), 0, 0}, {std::string("OFF 5\0", 6), 1500, 0},
        {"OFF 6", 1500, 1500}, {"OFF 0", 1500, 1500}, {"OFF1", 1500, 1500}, {"OFF 11", 1500, 1500}, {"OFFF", 1500, 1500}, {"O FF", 1500, 1500}, {"OFF x", 1500, 1500}, {" OF", 1500, 1500}};
    for (const std::string &cut : {std::string(), std::string("SET 1 15"), std::string("SET 1 1600"), std::string("O"), std::string("OF"), std::string("OFF "),
                                   std::string("OFF 2"), std::string("SET\0", 4), std::string(23, 'x'), std::string(60, '7')})
        for (const auto &e : ends)
        {
            send("OFF");
            send("SET 1 1500");
            send("SET 5 1500");
            Serial.in = cut;
            run(2);
            const bool off = e.s1 == 0 || e.s5 == 0, two = off && cut.find("OFF") != std::string::npos; // two are for all
            Serial.out.clear();
            Serial.in += e.off + "\n";
            run(2);
            CHECK(printed(off ? "OK: off\r\n" : "ERR: ") && printed("OK") == off && pulses(two ? 0 : e.s1, 0, 0, 0, two ? 0 : e.s5));
            CHECK(send("").empty());
            CHECK(send("SET 1 1200") == "OK: servo 1 1200\r\n"); // the next line is a new one
        }

    // Two OFFs in a line are two lines without the line end between them, so all servos
    // stop. The count starts again with each line.
    for (const char *line : {"OFFOFF 1", "OFF OFF 1", "OFF 2OFF 1", "OFF 1 OFF 5", "OFF 5 1500OFF 1", "off 3off 3", "OFFOFFOFF 2"})
    {
        const auto both = [] {
            send("SET 1 1500");
            send("SET 5 1500");
        };
        both();
        CHECK(send(line) == "OK: off\r\n" && none());
        both();
        CHECK(send("OFF 1") == "OK: off\r\n" && pulses(0, 0, 0, 0, 1500));
        CHECK(refused("OFF 1 x")); // and not counted against the next line
        CHECK(send("OFF 1") == "OK: off\r\n" && pulses(0, 0, 0, 0, 1500));
        Serial.in = "OFF 1 x";
        run(5100); // dropped
        CHECK(send("OFF 1") == "OK: off\r\n" && pulses(0, 0, 0, 0, 1500));
        Serial.in = "OFF 1 x";
        run(2);
        Serial.in = std::string(63, 'x');
        run(150);
        both();
        CHECK(send("OFF 1") == "OK: off\r\n" && pulses(0, 0, 0, 0, 1500));
    }

    // Half a line that stops for 5 s is dropped: neither its rest nor a line end runs it.
    // An OFF in it counts, also with its rest only.
    struct { const char *half, *rest, *reply; int s1, s5; } cuts[] = {
        {"SET 1 1800", "\n", "ERR: line cut", 1500, 1500}, {"SET 1 18", "00\n", "ERR: line cut", 1500, 1500}, {"SET 1", "SET 5 1800\n", "ERR: line cut", 1500, 1800},
        {"xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "SET 5 1800\n", "ERR: line cut", 1500, 1800}, {"OFF", "\n", "OK: off", 0, 0},
        {"SET 1 1OFF 5", "SET 1 1800\n", "OK: off", 1800, 0}, {"OF", "F\n", "ERR: line cut", 0, 0}};
    for (const auto &c : cuts)
    {
        send("SET 1 1500");
        send("SET 5 1500");
        Serial.in = c.half;
        run(2);
        Serial.out.clear();
        run(4900);
        CHECK(pulse[0] == 1500 && pulse[4] == 1500 && !printed("ERR"));
        run(200);
        CHECK(printed(c.reply)); // with nothing behind it
        if (strstr(c.half, "OFF"))
            CHECK(!pulse[4]);
        Serial.in = c.rest;
        run(5);
        CHECK(printed(c.reply) && pulses(c.s1, 0, 0, 0, c.s5));
        CHECK(printed("ERR") == (c.reply[0] == 'E'));
    }
    send("OFF");
    // What is left of an old line does not make the next one old.
    Serial.in = "SET 1 1";
    run(2);
    hostLevel[ESTOP] = LOW;
    run(5);
    hostLevel[ESTOP] = HIGH;
    run(5000);
    Serial.in = "SET 1 1300\n";
    run(4);
    CHECK(pulses(1300, 0, 0, 0, 0));
    run(6000);
    CHECK(send("SET 1 1400") == "OK: servo 1 1400\r\n"); // nor does a pause between two lines
    // One typed slowly counts.
    for (const char *k : {"SET 1", " 1", "7", "0", "0", "\n"})
    {
        run(4900);
        Serial.in = k;
        run(2);
    }
    CHECK(pulses(1700, 0, 0, 0, 0));
    // A byte that is there when the 5 s end, but waits behind a reply, is not late.
    Serial.in = "SET 1 160";
    run(2);
    Serial.room = 0;
    run(4990);
    Serial.in = "0\n";
    run(100);
    Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
    run(2);
    CHECK(pulses(1600, 0, 0, 0, 0));
    lateByte::test(run, [] { return pulse[0] == 1500; }, "SET 1 150", "0\n", "SET 1 1500\n", "SET 1 1OFF");
    lateByte::cuts(run, [] { return std::vector<int>(pulse, pulse + SERVOS); }, {"SET 1 1500", "SET 5 2000", " SET  3  1000 "});

    // An OFF counts however old it is. It turns nothing on and clears nothing,
    // and one with more text behind it is an old line like any other.
    send("OFF");
    struct { const char *before, *after, *reply; bool stops; } offs[] = {
        {"OF", "F\n", "OK: off", true}, {"", "OFF\n", "OK: off", true}, {"OFF 5", "\n", "OK: off", true},
        {" O", "FF 5\n", "OK: off", true}, {"OFF 1", "\n", "OK: off", false},
        {"OFF ", "SET 1 1500\n", "ERR: STALE", false}, {"OF", "F 5 5\n", "ERR: STALE", false},
        {"OFFSET ", "1 1500\n", "ERR: STALE", false}, {"SET 1 1500 ", "OFF\n", "OK: off", true},
        {"OFF                                          ", "\n", "OK: off", true}};
    for (const auto &l : offs)
    {
        CHECK(send("SET 5 1500") == "OK: servo 5 1500\r\n");
        Serial.out.clear();
        Serial.in = l.before;
        run(2);
        hostAnalog[A6] = 0; // a short dip: servo 5 is still driven
        run(20);
        CHECK(pulses(0, 0, 0, 0, 1500));
        Serial.room = 0;
        Serial.in += l.after;
        hostAnalog[A6] = 522;
        run(1);
        Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
        run(2);
        CHECK(printed(l.reply));
        CHECK(pulses(0, 0, 0, 0, l.stops ? 0 : 1500));
        CHECK(!tripped);
        send("OFF");
        run(1000);
    }
    send("SET 5 1500");
    hostAnalog[A6] = 0;
    run(150);
    Serial.in = "OF";
    run(2);
    hostAnalog[A6] = 522;
    run(2);
    CHECK(send("F") == "OK: off\r\n");
    CHECK(none() && tripped); // amber until a SET

    // A zero byte does not end a line early.
    send("OFF");
    Serial.out.clear();
    Serial.in = std::string("SET 1 1500\0 1\n", 14);
    run(2);
    CHECK(none() && printed("ERR: line too long\r\n"));

    // A rail that flickers trips on the third dip within a second; dips further
    // apart are let pass.
    send("SET 1 1500");
    for (int i = 0; i < 6; i++)
    {
        hostAnalog[A6] = 0;
        run(90);
        hostAnalog[A6] = 522;
        run(500);
    }
    CHECK(pulses(1500, 0, 0, 0, 0));
    run(1000);
    Serial.out.clear();
    int dips = 0;
    while (pulse[0] && dips < 20)
    {
        dips++;
        hostAnalog[A6] = 0;
        run(90);
        hostAnalog[A6] = 522;
        run(10);
    }
    CHECK(dips == 3 && none() && printed("ERR: RAIL, pulses off\r\n"));
    // Any three count, also after earlier ones: the first series starts them
    // at 0, 900, 1100 and 1300 ms. 1000 ms from a first to a third is let pass.
    struct { int gap[3]; bool trips; int last; } series[] = {
        {{900, 200, 200}, true, 3}, {{100, 900, 100}, false, 3}, {{100, 899, 100}, true, 2}};
    for (const auto &t : series)
    {
        CHECK(send("SET 1 1500") == "OK: servo 1 1500\r\n");
        int at = 0;
        for (int i = 0; i < 4 && pulse[0]; i++)
        {
            hostAnalog[A6] = 0;
            run(10);
            hostAnalog[A6] = 522;
            at = i;
            if (i < 3)
                run(t.gap[i] - 10);
        }
        CHECK(none() == t.trips);
        CHECK(at == t.last);
        run(1); // the rail is back
        CHECK(send("OFF") == "OK: off\r\n");
    }
    send("SET 3 1500");
    send("OFF 3");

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
    for (int i = 0; i < 5; i++)
        pulse[i] = 0; // as in a fault
    stopFailed = true;
    Serial.out.clear();
    printState();
    CHECK(Serial.out.size() <= 63 && printed(" ext:1 fault:stop\r\n"));
    stopFailed = false;

    // Held at power-up.
    for (int i = 0; i < 5; i++)
        servo[i].detach(), pulse[i] = 0;
    hostAnalog[A6] = 0;
    boot(LOW);
    run(1);
    CHECK(led(50, 0, 0));
    CHECK(send("SET 1 1500") == "ERR: ESTOP\r\n");
    CHECK(none());
    return checkReport("test_firmware");
}
