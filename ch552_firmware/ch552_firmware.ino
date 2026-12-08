// T-Encoder Shield V1.0 (CH552) -> UART-Bruecke zum ESP32 (T-Encoder)
//
// Pins laut offiziellem LilyGO-Repo (Xinyuan-LilyGO/T-Encoder-shield):
//   Taste 1      P1.4  (ch55xduino Pin 14), gegen GND, Pull-up
//   Taste 2      P3.2  (ch55xduino Pin 32), gegen GND, Pull-up
//   APA102 CLK   P1.7  (Hardware-SPI SCK)
//   APA102 DATA  P1.5  (Hardware-SPI MOSI)
//   UART0        P3.0 RXD / P3.1 TXD  -> ESP32 (GPIO15 = RX, GPIO4 = TX)
//
// Protokoll (ASCII, Zeilen mit \n, 9600 8N1):
//   CH552 -> ESP32:
//     "K<t1><t2>\n"   Tastenzustand, z.B. "K10" = Taste 1 gedrueckt. Wird bei
//                     jeder Aenderung und zusaetzlich alle 2 s gesendet.
//     "R\n"           einmalig nach dem Start (ESP32 sendet dann die LED-Farbe neu)
//   ESP32 -> CH552:
//     "A r g b\n"     alle LEDs auf Farbe (0..255)
//     "L i r g b\n"   LED i (0..7) auf Farbe
//     "B n\n"         globale APA102-Helligkeit 0..31 (Standard 31)
//
// Arduino-IDE: Board-Paket "ch55xduino", Board "CH552", Clock 16 MHz (internal),
// USB Settings egal (USB wird nicht benutzt).

#include <Arduino.h>
#include <SPI.h>

#define KEY1_PIN 14
#define KEY2_PIN 32
#define UART_BAUD 9600
#define LED_COUNT 8          // Offizielles Beispiel sendet 8 Frames (7 LEDs bestueckt)
#define KEY_REPORT_MS 2000

static uint8_t ledR[LED_COUNT], ledG[LED_COUNT], ledB[LED_COUNT];
static uint8_t brightness = 31;

static uint8_t rx[24];
static uint8_t rxLen = 0;
static uint8_t rxOverflow = 0;
static uint8_t pos;

static uint8_t keyState = 0;      // Bit0 = Taste 1, Bit1 = Taste 2 (entprellt)
static uint8_t keyLast = 0;       // zuletzt aufgenommene Rohabtastung
static uint8_t keyStable = 0;
static uint32_t lastReport = 0;

static void sendStr(const char *s)
{
    while (*s)
        Serial0_write(*s++);
}

static void showLeds(void)
{
    uint8_t i;
    SPI_transfer(0); SPI_transfer(0); SPI_transfer(0); SPI_transfer(0);
    for (i = 0; i < LED_COUNT; i++)
    {
        SPI_transfer(0xE0 | (brightness & 0x1F));
        SPI_transfer(ledB[i]);
        SPI_transfer(ledG[i]);
        SPI_transfer(ledR[i]);
    }
    SPI_transfer(0xFF); SPI_transfer(0xFF); SPI_transfer(0xFF); SPI_transfer(0xFF);
}

// Liest die naechste Zahl aus dem Zeilenpuffer, -1 wenn keine mehr da ist.
static int16_t nextNum(void)
{
    uint16_t v = 0;
    while (pos < rxLen && (rx[pos] == ' ' || rx[pos] == ','))
        pos++;
    if (pos >= rxLen || rx[pos] < '0' || rx[pos] > '9')
        return -1;
    while (pos < rxLen && rx[pos] >= '0' && rx[pos] <= '9')
    {
        v = v * 10 + (rx[pos] - '0');
        if (v > 999)
            v = 999;
        pos++;
    }
    return (int16_t)v;
}

static uint8_t clamp255(int16_t v)
{
    if (v < 0) return 0;
    if (v > 255) return 255;
    return (uint8_t)v;
}

static void handleLine(void)
{
    int16_t a, r, g, b;
    uint8_t i;
    if (rxLen < 1)
        return;
    pos = 1;
    switch (rx[0])
    {
    case 'A':
        r = nextNum(); g = nextNum(); b = nextNum();
        if (r < 0 || g < 0 || b < 0)
            return;
        for (i = 0; i < LED_COUNT; i++)
        {
            ledR[i] = clamp255(r); ledG[i] = clamp255(g); ledB[i] = clamp255(b);
        }
        showLeds();
        break;
    case 'L':
        a = nextNum(); r = nextNum(); g = nextNum(); b = nextNum();
        if (a < 0 || a >= LED_COUNT || r < 0 || g < 0 || b < 0)
            return;
        ledR[a] = clamp255(r); ledG[a] = clamp255(g); ledB[a] = clamp255(b);
        showLeds();
        break;
    case 'B':
        a = nextNum();
        if (a < 0)
            return;
        brightness = (a > 31) ? 31 : (uint8_t)a;
        showLeds();
        break;
    default:
        break;
    }
}

static void reportKeys(void)
{
    Serial0_write('K');
    Serial0_write((keyState & 1) ? '1' : '0');
    Serial0_write((keyState & 2) ? '1' : '0');
    Serial0_write('\n');
    lastReport = millis();
}

void setup()
{
    pinMode(KEY1_PIN, INPUT_PULLUP);
    pinMode(KEY2_PIN, INPUT_PULLUP);
    Serial0_begin(UART_BAUD);
    SPI_begin();
    SPI_beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE3));
    showLeds();               // alle aus
    sendStr("R\n");
    reportKeys();
}

void loop()
{
    uint8_t raw;

    // --- UART vom ESP32: Zeilen sammeln und ausfuehren ---
    while (Serial0_available())
    {
        char c = Serial0_read();
        if (c == '\n')
        {
            if (!rxOverflow)
                handleLine();
            rxLen = 0;
            rxOverflow = 0;
        }
        else if (c != '\r')
        {
            if (rxLen < sizeof(rx))
                rx[rxLen++] = c;
            else
                rxOverflow = 1;
        }
    }

    // --- Tasten: aktiv low, 2 identische Abtastungen im Abstand 5 ms = stabil ---
    raw = 0;
    if (!digitalRead(KEY1_PIN)) raw |= 1;
    if (!digitalRead(KEY2_PIN)) raw |= 2;
    if (raw == keyLast)
    {
        if (raw != keyStable)
        {
            keyStable = raw;
            keyState = raw;
            reportKeys();
        }
    }
    keyLast = raw;

    if ((uint32_t)(millis() - lastReport) >= KEY_REPORT_MS)
        reportKeys();

    delay(5);
}
