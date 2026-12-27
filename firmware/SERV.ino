// Slice_SERV rev B: pulses for five hobby servos.
//
// Nothing is sent until a command. Serial, 115200 baud, one command per line:
//   SET <1-5> <us>            hold a servo at this pulse width
//   LIMIT <1-5> <min> <max>   its allowed range, inside 500-2500; servo off
//   OFF [1-5]                 stop the pulses of one servo, or of all
// Every second it prints the state: the pulse widths (0 = no pulses), the
// servo rail in volts and whether an external supply is present:
//   ST estop:0 us:1500,0,0,0,0 rail:5.10 ext:0
// and " fault:stop" at its end while a stop has not switched the rail off.
#include <Servo.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

const uint8_t SERVOS = 5;
const uint8_t SERVO_PIN[SERVOS] = {6, 7, 8, 9, 10};
const uint8_t ESTOP_PIN = 2; // U2's buffered e-stop, LOW = stop
const uint8_t RAIL_PIN = A6; // the servo rail, halved
const uint8_t EXT_PIN = A7;  // about 5 V while an external supply is present

const int US_MIN = 500, US_MAX = 2500; // the widest LIMIT takes
const unsigned long PRINT_MS = 1000;
const unsigned long RX_IDLE_MS = 100;
const unsigned long RX_LINE_MS = 5000; // a line that stops for longer is dropped
// Under 3 V the servos have no power. A change of source takes the rail down
// for about 20 ms, which does not count.
const int RAIL_MIN = 307; // 3 V / 2 in ADC counts
const unsigned long RAIL_MS = 100;
const uint8_t RAIL_DIPS = 3; // this many dips within a second do count
// After a stop the rail is under 3 V within 0.1 s and stays at up to 2.6 V for
// seconds. If it is still up after a second, a part of the stop has failed. The
// limits allow for a Nano on USB, whose 5 V can be 4.3 V: 2.6 V then reads as 3.0 V.
// At the other end, 4.8 V on J7 through a shorted Q2 leaves about 4 V.
const int STOP_ON = 358;  // 3.5 V / 2: still on
const int STOP_OFF = 332; // 3.25 V / 2: off
const unsigned long STOP_MS = 1000;

Servo servo[SERVOS];
int pulse[SERVOS]; // us, 0 = no pulses
int lowest[SERVOS] = {1000, 1000, 1000, 1000, 1000};
int highest[SERVOS] = {2000, 2000, 2000, 2000, 2000};

// No internal pull-up: it would hold an open line at run
bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
bsc::StatusLed statusLed; // D1 on D5
bool tripped = false;     // pulses stopped by lost power or input, until a SET
bool stopFailed = false;  // the rail stayed on in a stop, until it has been off

void drive(uint8_t i, int us) {
  noInterrupts(); // so that no pulse goes out between the two
  if (!servo[i].attached()) servo[i].attach(SERVO_PIN[i], US_MIN, US_MAX);
  servo[i].writeMicroseconds(us);
  interrupts();
  pulse[i] = us;
}

// Lets a pulse end first: cut short it is a position of its own, and detach()
// alone would leave the pin HIGH. A pulse is 2.5 ms at most.
void stopPulses(uint8_t i) {
  while (pulse[i]) {
    noInterrupts();
    if (digitalRead(SERVO_PIN[i]) == LOW) {
      servo[i].detach();
      pulse[i] = 0;
    }
    interrupts();
  }
}

void stopAll() {
  for (uint8_t i = 0; i < SERVOS; i++) stopPulses(i);
}

// U5, the buck and U6 have already cut the servos' power and signals. They come
// back by themselves on release, so the pulses stay off until a new SET.
void onEstop(bsc::EStop::Event e) {
  if (e == bsc::EStop::Pressed) stopAll();
}

// The buffered line stops the hardware, and D2 reads the same line. Every HIGH sample
// starts the second again: a line that chatters lets the rail come back.
void pollStop(int rail) {
  static unsigned long since = millis(); // the last sample against the state that may come next
  const bool against = stopFailed ? rail >= STOP_OFF : rail < STOP_ON || digitalRead(ESTOP_PIN) == HIGH;
  if (against) since = millis();
  if (millis() - since < (stopFailed ? RAIL_MS : STOP_MS)) return;
  since = millis();
  stopFailed = !stopFailed;
  tripped = true; // amber until a SET, also once the rail is off
  if (stopFailed) Serial.println(F("ERR: STOP, rail still on"));
}

bool railOn() { return analogRead(RAIL_PIN) >= RAIL_MIN; }

// Servo power can fail while USB keeps the Nano running. Pulses that went on
// would throw the servos to their positions when it returns.
void pollRail(bool on) {
  static unsigned long lastOn = 0;
  static unsigned long dipAt[RAIL_DIPS]; // the last ones, newest first
  static uint8_t dips = 0;
  static bool wasOn = true;
  bool any = false;
  for (uint8_t i = 0; i < SERVOS; i++) any |= pulse[i] > 0;
  if (!any) dips = 0;
  if (any && wasOn && !on) {
    for (uint8_t i = RAIL_DIPS - 1; i; i--) dipAt[i] = dipAt[i - 1];
    dipAt[0] = millis();
    if (dips < RAIL_DIPS) dips++;
  }
  wasOn = on;
  const bool flicker = dips == RAIL_DIPS && dipAt[0] - dipAt[RAIL_DIPS - 1] < 1000;
  if (!any || on) {
    lastOn = millis();
  } else if (flicker || millis() - lastOn >= RAIL_MS) {
    tripped = true;
    stopAll();
    Serial.println(F("ERR: RAIL, pulses off"));
  }
}

void printOk(const __FlashStringHelper *what, long n, long a) {
  Serial.print(F("OK: "));
  Serial.print(what);
  Serial.print(n);
  Serial.print(' ');
  Serial.print(a);
}

uint8_t offSeen = 0; // of "OFF 1" at the end of what was read: 3 is OFF, 4 the space, 5 the servo
uint8_t offs = 0; // how many OFFs stand in this line

// Follows every byte of the lines. At the end of one that ends in OFF or OFF <n> it
// stops those pulses, whatever is before it, and returns true: refused behind a cut
// line, it would leave a servo driven.
bool takeOff(char c) {
  static uint8_t i;
  if (c == '\r' || c == '\0') return false;
  c = toupper(c);
  if (c == '\n') {
    const uint8_t was = offSeen;
    offSeen = 0;
    // Two are two lines without the line end between them: all servos.
    const bool two = offs >= 2;
    offs = 0;
    if (was < 3) return false;
    if (was == 5 && !two) stopPulses(i);
    else stopAll();
    Serial.println(F("OK: off"));
    return true;
  }
  if (c == 'O') offSeen = 1;
  else if (c == 'F' && (offSeen == 1 || offSeen == 2)) offs += ++offSeen == 3 && offs < 2;
  else if (c == ' ' && offSeen >= 3) offSeen = max(offSeen, 4);
  else if (c >= '1' && c < '1' + SERVOS && offSeen == 4) {
    offSeen = 5;
    i = c - '1';
  } else offSeen = 0;
  return false;
}

void handleLine(char *line) {
  char *arg[4];
  uint8_t n = 0;
  for (char *t = strtok(line, " "); t; t = strtok(nullptr, " ")) {
    if (n == 4) {
      Serial.println(F("ERR: too many arguments"));
      return;
    }
    arg[n++] = t;
  }
  if (!n) return;

  long s = 0, a, b;
  if (n == 1 || bsc::parseLong(arg[1], 1, SERVOS, &s)) {
    const uint8_t i = s - 1;
    if (n == 3 && !strcmp(arg[0], "SET") && bsc::parseLong(arg[2], US_MIN, US_MAX, &a)) {
      if (estop.asserted()) {
        Serial.println(F("ERR: ESTOP"));
      } else if (stopFailed) {
        Serial.println(F("ERR: STOP, rail has not been off since"));
      } else if (!railOn()) {
        Serial.println(F("ERR: RAIL"));
      } else if (a < lowest[i] || a > highest[i]) {
        Serial.println(F("ERR: outside LIMIT"));
      } else {
        drive(i, a);
        tripped = false;
        printOk(F("servo "), s, a);
        Serial.println();
      }
      return;
    }
    if (n == 4 && !strcmp(arg[0], "LIMIT") && bsc::parseLong(arg[2], US_MIN, US_MAX, &a) &&
        bsc::parseLong(arg[3], a, US_MAX, &b)) {
      if (pulse[i]) {
        Serial.println(F("ERR: OFF first"));
      } else {
        lowest[i] = a;
        highest[i] = b;
        printOk(F("limit "), s, a);
        Serial.print(' ');
        Serial.println(b);
      }
      return;
    }
  }
  Serial.println(F("ERR: SET <1-5> <us> | LIMIT <1-5> <min> <max> | OFF [1-5]"));
}

char rxLine[24];
uint8_t rxLen = 0;      // stops at sizeof rxLine, which marks a line too long
bool rxOverrun = false; // dropping input until the line is idle
uint8_t rxOld = 0;      // unread bytes from before the end of the last stop
bool rxStale = false;   // the line in hand has a byte from before it

// A line begun before a stop, or while it lasted, must not run after it: only a
// new command may move a servo. No power on the rail counts as a stop here.
void pollStale(bool held) {
  static bool wasHeld = false;
  if (wasHeld && !held) {
    rxOld = Serial.available();
    rxStale = rxLen > 0;
  }
  wasHeld = held;
}

// A full receive buffer may have lost bytes, and what is left can join up into
// a command that was never sent, such as another position. So nothing from
// before the line has been idle for RX_IDLE_MS is used. The lost bytes may have
// been an OFF, so the pulses stop. The core gives no sign of a loss, but the
// buffer stays full until it is read, so this runs every pass, whatever else
// holds commands back.
void pollOverrun() {
  static unsigned long lastRx = 0;
  if (!rxOverrun) {
    if (Serial.available() < SERIAL_RX_BUFFER_SIZE - 1) return;
    rxOverrun = true;
    rxLen = 0;
    offs = 0;
    rxStale = false;
    tripped = true;
    stopAll();
    Serial.println(F("ERR: OVERRUN, pulses off"));
    lastRx = millis();
  }
  while (Serial.available()) {
    Serial.read();
    lastRx = millis();
  }
  if (millis() - lastRx >= RX_IDLE_MS) {
    rxOverrun = false;
    rxOld = 0; // those were dropped with the rest
  }
}

// Half a line would wait for ever: its rest, or just a line end, would run it hours
// later. So it is dropped once it has waited for RX_LINE_MS, also if nothing more comes.
// Only an OFF at its end counts, and half an OFF with its rest. n is how many bytes wait:
// asked again, a byte that came in between would be read without this check.
bool dropCut(int n) {
  static unsigned long lastByte = 0;
  const bool cut = !n && rxLen && millis() - lastByte >= RX_LINE_MS;
  if (n || cut) lastByte = millis();
  if (!cut) return false;
  rxLen = 0;
  rxStale = false;
  if (offSeen >= 3) takeOff('\n');
  else Serial.println(F("ERR: line cut, send it again"));
  offs = 0;
  return true;
}

// At most one line per loop pass.
void pollSerial() {
  int n = Serial.available();
  if (dropCut(n)) return;
  while (n--) {
    const char c = Serial.read();
    if (rxOld) {
      rxOld--;
      rxStale = true;
    }
    if (takeOff(c)) { // however old: servos may still be driven after a dip in the rail
      rxLen = 0;
      rxStale = false;
      return;
    }
    if (c == '\r') continue;
    if (c == '\0') rxLen = sizeof rxLine; // it would end the line early
    if (c != '\n') {
      if (rxLen < sizeof rxLine) rxLine[rxLen++] = c;
      continue;
    }
    const bool fits = rxLen < sizeof rxLine, stale = rxStale && rxLen;
    if (fits) rxLine[rxLen] = '\0';
    rxLen = 0;
    rxStale = false;
    if (stale) Serial.println(F("ERR: STALE, send it again"));
    else if (fits) handleLine(rxLine);
    else Serial.println(F("ERR: line too long"));
    return;
  }
}

// At most 57 characters, so it fits the empty transmit buffer. The fault comes with no
// pulses, and is at the end: the rest of the line is the same as without it.
void printState() {
  Serial.print(F("ST estop:"));
  Serial.print(estop.asserted() ? 1 : 0);
  Serial.print(F(" us:"));
  for (uint8_t i = 0; i < SERVOS; i++) {
    if (i) Serial.print(',');
    Serial.print(pulse[i]);
  }
  Serial.print(F(" rail:"));
  Serial.print(analogRead(RAIL_PIN) * (2 * 5.0 / 1023), 2);
  Serial.print(F(" ext:"));
  Serial.print(analogRead(EXT_PIN) > 511 ? 1 : 0);
  Serial.println(stopFailed ? F(" fault:stop") : F(""));
}

// What reset the Nano, from the flags in MCUSR. optiboot clears them before the
// sketch starts, so behind it this is usually "unknown".
const __FlashStringHelper *resetCause(uint8_t flags) {
  if (flags & _BV(WDRF)) return F("watchdog");
  if (flags & _BV(PORF)) return F("power-on");
  if (flags & _BV(BORF)) return F("brown-out");
  if (flags & _BV(EXTRF)) return F("reset pin");
  return F("unknown");
}

void setup() {
  // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
  // wdt_disable() does. Without a bootloader nothing else clears it.
  const uint8_t resetFlags = MCUSR;
  MCUSR = 0;
  wdt_disable();
  for (uint8_t i = 0; i < SERVOS; i++) {
    digitalWrite(SERVO_PIN[i], LOW);
    pinMode(SERVO_PIN[i], OUTPUT);
  }
  estop.begin();
  statusLed.begin();
  statusLed.set(bsc::StatusLed::Boot);
  Serial.begin(115200);
  bsc::bootWait(estop, 1000, onEstop);
  // On a line of its own even if a reset cut one short, and with what a reset
  // loses, so a controller can tell that one happened
  Serial.print(F("\r\nSERV ready. Reset: "));
  Serial.print(resetCause(resetFlags));
  Serial.println(F(". No pulses, limits 1000-2000"));
  wdt_enable(WDTO_250MS);
}

void loop() {
  wdt_reset();
  onEstop(estop.poll(millis()));
  const int rail = analogRead(RAIL_PIN);
  const bool power = rail >= RAIL_MIN;
  pollRail(power);
  pollStop(rail);
  pollStale(estop.asserted() || !power || stopFailed);
  pollOverrun();
  // Red and amber in turn while a stop has not switched the rail off
  const bool red = estop.asserted() && !(stopFailed && millis() & 256);
  statusLed.set(bsc::StatusLed::stateFor(red, tripped));

  // One line per pass, once the last has gone out, so printing never waits.
  if (Serial.availableForWrite() < SERIAL_TX_BUFFER_SIZE - 1) return;
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= PRINT_MS) {
    lastPrint = millis();
    printState();
  } else if (!rxOverrun) {
    pollSerial();
  }
}
