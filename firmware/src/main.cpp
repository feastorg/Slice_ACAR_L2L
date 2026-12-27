// Slice_ACAR_L2L bench test sketch, for the steps of docs/testing.md. It is not the
// product firmware: nothing on I2C, and it does not understand what the EZOs say.
//
// It joins USB (115200 baud) and one of the two EZOs (9600 baud, its switch at 5V UART).
// A line ends with CR, LF or both. These words stay here, in any case; every other line
// goes to the chosen EZO with a CR, and is shown behind "CH1>" or "CH2>":
//   1, 2  choose the channel; 1 at the start. The other one is not heard
//   off   its OFF pin LOW: the carrier and its EZO are off
//   on    its OFF pin an input again: the carrier pulls it up and is on
//   d2    prints the e-stop input, D2=0 is a stop
//   loop  prints its receive pin with its transmit pin LOW, then HIGH: CH1 D8=0 1
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

static const uint8_t ESTOP_PIN = 2;
static const uint8_t INT_PIN = 3;
static const uint8_t SYNC_PIN = 4;
// Channel 1, channel 2.
static const uint8_t OFF_PIN[] = {5, 6}; // the carrier's OFF: LOW or an input, never HIGH
static const uint8_t TX_PIN[] = {7, 9};
static const uint8_t RX_PIN[] = {8, 10};

static const uint8_t LINE_CHARS = 40;
// Of the 63 bytes that wait for USB, the longest answer to a line. Printing never waits.
static const uint8_t ANSWER_ROOM = 50;

// A stop only shows. It leaves the carriers as they are: their supplies move nothing and
// heat nothing, and the readings go on.
static bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
static bsc::StatusLedOn<12> statusLed; // bsc::StatusLed would drive D5, an OFF pin
static SoftwareSerial ezo[] = {{RX_PIN[0], TX_PIN[0]}, {RX_PIN[1], TX_PIN[1]}};
static uint8_t ch = 0; // the chosen channel, and the only one that listens

static char line[LINE_CHARS + 1];
static uint8_t len = 0;
static const char *sending = nullptr; // the rest of the line that goes to an EZO

static void printChannel()
{
    Serial.print(F("CH"));
    Serial.print(ch + 1);
}

static void loopTest()
{
    // Or the LOW would come in as a character.
    ezo[ch].stopListening();
    // 10 us each: too short for a start bit at 9600 baud, should an EZO be there.
    digitalWrite(TX_PIN[ch], LOW);
    delayMicroseconds(10);
    const int low = digitalRead(RX_PIN[ch]);
    digitalWrite(TX_PIN[ch], HIGH);
    delayMicroseconds(10);
    const int high = digitalRead(RX_PIN[ch]);
    ezo[ch].listen();
    printChannel();
    Serial.print(F(" D"));
    Serial.print(RX_PIN[ch]);
    Serial.print('=');
    Serial.print(low);
    Serial.print(' ');
    Serial.println(high);
}

static void doLine()
{
    if (!strcmp(line, "1") || !strcmp(line, "2"))
    {
        ch = line[0] - '1';
        ezo[ch].listen();
        printChannel();
        Serial.println();
    }
    else if (!strcasecmp(line, "off"))
    {
        digitalWrite(OFF_PIN[ch], LOW);
        pinMode(OFF_PIN[ch], OUTPUT);
        printChannel();
        Serial.println(F(" off"));
    }
    else if (!strcasecmp(line, "on"))
    {
        pinMode(OFF_PIN[ch], INPUT);
        printChannel();
        Serial.println(F(" on"));
    }
    else if (!strcasecmp(line, "d2"))
    {
        Serial.print(F("D2="));
        Serial.println(digitalRead(ESTOP_PIN));
    }
    else if (!strcasecmp(line, "loop"))
        loopTest();
    else
    {
        printChannel();
        Serial.print(F("> "));
        Serial.println(line);
        sending = line;
    }
}

static void takeChar(char c)
{
    static bool bad = false; // too long, or with a character that no command has
    if (c == '\r' || c == '\n')
    {
        line[len] = 0;
        if (bad)
            Serial.println(F("not sent, type it again"));
        else if (len)
            doLine();
        len = 0;
        bad = false;
    }
    else if (c < ' ' || c > '~' || len == LINE_CHARS)
        bad = true;
    else
        line[len++] = c;
}

void setup()
{
    // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
    // wdt_disable() does. Without a bootloader nothing else clears it.
    MCUSR = 0;
    wdt_disable();
    // Both go straight to the slot bus, which other Slices share.
    pinMode(INT_PIN, INPUT);
    pinMode(SYNC_PIN, INPUT);
    pinMode(OFF_PIN[0], INPUT);
    pinMode(OFF_PIN[1], INPUT);
    estop.begin();
    statusLed.begin();
    statusLed.set(statusLed.Boot);
    Serial.begin(115200);
    ezo[1].begin(9600);
    ezo[0].begin(9600); // the last one listens
    bsc::bootWait(estop, 1000, nullptr);
    Serial.println(F("Slice_ACAR_L2L test sketch, CH1: 1, 2, off, on, d2, loop"));
    wdt_enable(WDTO_1S);
}

void loop()
{
    wdt_reset();
    estop.poll(millis());
    statusLed.set(statusLed.stateFor(estop.asserted(), false));

    // The EZO ends a line with CR alone, which a terminal does not take for a new line.
    if (ezo[ch].available() && Serial.availableForWrite() >= 2)
    {
        const char c = ezo[ch].read();
        Serial.write(c);
        if (c == '\r')
            Serial.write('\n');
    }

    // One character a pass: each takes 1 ms, with the interrupts off.
    if (sending)
    {
        ezo[ch].write(*sending ? *sending : '\r');
        sending = *sending ? sending + 1 : nullptr;
    }
    else if (Serial.available() && Serial.availableForWrite() >= ANSWER_ROOM)
        takeChar(Serial.read());
}
