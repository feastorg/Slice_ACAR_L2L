// The bench sketch on a model of the board: the carriers' OFF pins, each EZO's two lines, a
// jumper wire from one to the other, and a USB side that takes what the buffer holds.
#include <Arduino.h>
#include "check.h"
#include "../../src/main.cpp"

static const int STOP = 2, OFF[] = {5, 6}, TX[] = {7, 9}, RX[] = {8, 10}, LED = 12;

static bool offDriven = false; // an OFF pin was HIGH from the Nano: as an output or a pull-up
static int wire = -1;          // the channel with the jumper from pin 4 to pin 5
static unsigned long lowAt, lowUs;
static void onPin(uint8_t pin)
{
    for (int c = 0; c < 2; c++)
    {
        offDriven |= hostLevel[OFF[c]] == HIGH || hostMode[OFF[c]] == INPUT_PULLUP;
        if (pin != TX[c])
            continue;
        if (hostLevel[pin] == LOW)
            lowAt = hostUs;
        else
            lowUs = hostUs - lowAt;
        if (wire == c)
        {
            hostLevel[RX[c]] = hostLevel[pin];
            if (hostLevel[pin] == LOW)
                ezo[c].receive(std::string(1, '\0')); // a start bit, if it listens
        }
    }
}
static bool usbTakes = true;
static void run(int ms)
{
    while (ms--)
    {
        hostMs++;
        if (usbTakes)
            Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
        loop();
    }
}
// What the sketch prints when this is typed, and what it sent to the EZOs.
static std::string toEzo[2];
static std::string type(const std::string &s)
{
    Serial.out.clear();
    ezo[0].out.clear();
    ezo[1].out.clear();
    Serial.in += s;
    run((int)s.size() * 2 + 10);
    toEzo[0] = ezo[0].out;
    toEzo[1] = ezo[1].out;
    return Serial.out;
}
static bool nothingSent() { return toEzo[0].empty() && toEzo[1].empty(); }
static bool ledIs(int r, int g, int b) { return hostLed[0] == g && hostLed[1] == r && hostLed[2] == b; }
static bool isOff(int c) { return hostMode[OFF[c]] == OUTPUT && hostLevel[OFF[c]] == LOW; }
static bool isOn(int c) { return hostMode[OFF[c]] == INPUT; }

int main()
{
    // The start: the stop line open, plain inputs, blue all through the boot wait, both
    // carriers on, and nothing for the EZOs.
    hostOnPin = onPin;
    static bool blue = true;
    hostOnRead = [] { blue &= ledIs(0, 0, 50); };
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    hostOnRead = nullptr;
    CHECK(blue && ledIs(0, 0, 50) && hostMs >= 1000);
    CHECK(hostMode[STOP] == INPUT && hostMode[3] == INPUT && hostMode[4] == INPUT);
    CHECK(hostMode[LED] == OUTPUT && hostLevel[LED] == LOW);
    CHECK(isOn(0) && isOn(1));
    for (int p : {0, 1, 11, 13, 18, 19})
        CHECK(hostMode[p] == -1);
    for (int c = 0; c < 2; c++)
        CHECK(ezo[c].baud == 9600 && ezo[c].rx == RX[c] && ezo[c].tx == TX[c] && ezo[c].out.empty());
    CHECK(Serial.baud == 115200);
    CHECK(Serial.out == "Slice_ACAR_L2L test sketch, CH1: 1, 2, off, on, d2, loop\r\n");
    CHECK(hostWdtWentOff && hostWdtOn && hostWdtTimeout == WDTO_1S && hostWdtOnMs >= 1000);
    ezo[1].receive("no\r"); // channel 1 is chosen
    ezo[0].receive("*RE\r");
    CHECK(type("") == "*RE\r\n");

    // The LED, and a frame only when the colour changes.
    CHECK(ledIs(50, 0, 0));
    hostLedBytes = hostWdtResets = 0;
    run(100);
    CHECK(hostLedBytes == 0 && hostWdtResets == 100);
    CHECK(type("d2\r") == "D2=0\r\n" && nothingSent());
    hostLevel[STOP] = HIGH;
    run(20);
    CHECK(ledIs(50, 0, 0));
    run(20);
    CHECK(ledIs(0, 25, 0) && hostLedBytes == 3 && !hostLedTorn && !hostMasked);

    const std::string longest(40, 'x');
    for (int c : {1, 0, 1})
    {
        const int other = 1 - c;
        const std::string name = c ? "CH2" : "CH1";
        CHECK(type(c ? "2\r\n" : "1\r\n") == name + "\r\n" && nothingSent());

        // Its own words, with each line end and in any case. None goes to an EZO, and the
        // other channel stays as it is, on or off.
        for (int otherOff = 0; otherOff < 2; otherOff++)
        {
            type(c ? "1\r" : "2\r");
            type(otherOff ? "off\r" : "on\r");
            type(c ? "2\r" : "1\r");
            for (const char *end : {"\r", "\n", "\r\n"})
                for (int upper = 0; upper < 2; upper++)
                {
                    CHECK(type(std::string(upper ? "OFF" : "off") + end) == name + " off\r\n" && nothingSent());
                    CHECK(isOff(c) && isOff(other) == !!otherOff && isOn(other) == !otherOff);
                    CHECK(type(std::string(upper ? "On" : "on") + end) == name + " on\r\n" && nothingSent());
                    CHECK(isOn(c) && isOff(other) == !!otherOff && isOn(other) == !otherOff);
                    CHECK(type(std::string(upper ? "D2" : "d2") + end) == "D2=1\r\n" && nothingSent());
                    CHECK(type(std::string(upper ? "Loop" : "loop") + end) ==
                          name + (c ? " D10=1 1\r\n" : " D8=1 1\r\n") && nothingSent());
                    CHECK(type(end).empty() && nothingSent());
                }
        }

        // The other channel is not heard.
        ezo[other].receive("no\r");
        ezo[c].receive("7.001\r*OK\r");
        CHECK(type("") == "7.001\r\n*OK\r\n");

        // A stop, and its end, leave the carriers as they are. The words count in a stop too.
        for (const char *word : {"off\r", "on\r"})
        {
            type(word);
            for (int level : {LOW, HIGH})
            {
                hostLevel[STOP] = level;
                run(100);
                CHECK(word[1] == 'f' ? isOff(c) : isOn(c));
                CHECK(ledIs(level ? 0 : 50, level ? 25 : 0, 0));
            }
        }
        hostLevel[STOP] = LOW;
        run(5);
        type("off\r");
        CHECK(isOff(c));
        type("on\r");
        CHECK(isOn(c));
        ezo[c].receive("7.001\r");
        CHECK(type("") == "7.001\r\n"); // readings go on
        hostLevel[STOP] = HIGH;
        run(50);

        // The data path: with the wire here, with it on the other channel, and without. Its
        // LOW is no start bit at 9600 baud, which is sampled after 52 us, and no character
        // comes in from it.
        const std::string prefix = name + (c ? " D10=" : " D8=");
        wire = c;
        CHECK(type("loop\r") == prefix + "0 1\r\n" && nothingSent());
        CHECK(lowUs >= 5 && lowUs < 40 && hostLevel[TX[c]] == HIGH);
        wire = other;
        CHECK(type("loop\r") == prefix + "1 1\r\n");
        wire = -1;
        hostLevel[RX[c]] = LOW;
        CHECK(type("loop\r") == prefix + "0 0\r\n");
        hostLevel[RX[c]] = HIGH;
        ezo[c].receive("*OK\r"); // it listens again
        CHECK(type("") == "*OK\r\n");

        // Every other line, as typed, with a CR and no line feed, to this channel alone.
        for (const char *end : {"\r", "\n", "\r\n"})
            for (const char *text : {"C,0", "i", "Status", "Cal,mid,7.00", "Name,off", "offs", "on1", "d", "loop,1", " off", "3", "12", "21"})
            {
                CHECK(type(std::string(text) + end) == name + "> " + text + "\r\n");
                CHECK(toEzo[c] == std::string(text) + "\r" && toEzo[other].empty());
            }

        // The longest line, and one more; a backspace, a zero and a byte above 126 spoil a
        // line. The next line is good again.
        CHECK(type(longest + "\r") == name + "> " + longest + "\r\n" && toEzo[c] == longest + "\r");
        for (const std::string &bad : {longest + "x", std::string("of\bff"), std::string("off\0", 4),
                                       std::string("off\xE9"), std::string("C\x7F,0")})
        {
            CHECK(type(bad + "\r\n") == "not sent, type it again\r\n" && nothingSent() && isOn(c));
            CHECK(type("i\r\n") == name + "> i\r\n" && toEzo[c] == "i\r");
        }
    }

    // One character a pass, as each holds the interrupts off for 1 ms. A line that is on its
    // way to channel 2 gets there whole before channel 1 is chosen.
    Serial.in = "Status\r";
    run(7);
    ezo[1].out.clear();
    for (int i = 1; i <= 7; i++)
    {
        run(1);
        CHECK((int)ezo[1].out.size() == i);
    }
    CHECK(type("C,0\r\n1\r\ni\r\noff\r\n") == "CH2> C,0\r\nCH1\r\nCH1> i\r\nCH1 off\r\n");
    CHECK(toEzo[1] == "C,0\r" && toEzo[0] == "i\r" && isOff(0) && isOn(1));
    type("on\r");

    // The chosen channel again: what it has received is not lost.
    ezo[0].receive("7.001\r");
    Serial.in = "1\r";
    CHECK(type("").find("CH1\r\n") != std::string::npos && Serial.out.size() == 12);

    // USB that takes nothing: no wait, and the stop still shows. Nothing is lost by it.
    usbTakes = false;
    Serial.waited = false;
    Serial.room = 3;
    Serial.out.clear();
    ezo[0].receive("1.234\r");
    hostLevel[STOP] = LOW;
    run(50);
    CHECK(ledIs(50, 0, 0) && Serial.out == "1.");
    Serial.in = "d2\r";
    run(50);
    CHECK(Serial.out == "1.");
    Serial.room = 49;
    run(50);
    CHECK(Serial.out == "1.234\r\n" && Serial.in == "d2\r");
    usbTakes = true;
    CHECK(type("") == "D2=0\r\n");
    // The longest answer fits.
    Serial.room = 50;
    usbTakes = false;
    Serial.in = longest + "\r";
    run(100);
    CHECK(Serial.out.find("CH1> " + longest + "\r\n") != std::string::npos);
    CHECK(!Serial.waited);

    CHECK(hostMode[STOP] == INPUT);
    CHECK(!offDriven); // never HIGH, in all of this
    return checkReport("test_sketch");
}
