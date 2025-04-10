#include <Arduino.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#include <Serial.h>
#include <SPI.h>

// Define the number of LEDs
#define NUM_LEDS 7

// Define the SPI pins
#define DATA_PIN 15 // P1.5   // 11
#define CLOCK_PIN 17 // P1.7  // 13

// Define the button pins
#define BUTTON1_PIN 14 // P1.4  // 2
#define BUTTON2_PIN 32 // P3.2  // 3

// Define the debounce time in milliseconds
#define DEBOUNCE_TIME 50

#define BUFFER_SIZE 20 // Define the buffer size
/*
Unlike most modern architectures including AVR, MCS51 has 2 RAM regions, internal data memory, and external data memory. For CH552, the internal one is only 256 bytes, and the external one is 1024 bytes.
CH55xduino uses the default Small Model for SDCC memory models. The small memory model will allocate all variables in internal, directly addressable RAM by default. Variables stored in external RAM must be declared with the xdata or far keyword.
CH55xduino also put the stack in internal RAM. So there isn't much space left for variables. If your variable doesn't need fast access, use __xdata when you declare it.
For example, if you are trying to allocate a lot of space in internal RAM.
uint8_t testArr[128];

You will trigger an error. ?ASlink-Error-Could not get 130 consecutive bytes in internal RAM for area DSEG. This can be avoided by using
__xdata uint8_t testArr[128];

For the default Arduino setting, 148 bytes are reserved for USB endpoints. There will be 876 bytes usable for external RAM.
You can see the memory mapping by opening the map and mem file generated along with the hex file.
*/


// Define the LED color structure
typedef struct {
  uint8_t r;
  uint8_t g;
  uint8_t b;
} RGB;

// Create an array to store the LED colors
RGB leds[NUM_LEDS];

// Variables to store button states
bool button1State = LOW;
bool button2State = LOW;
bool lastButton1State = LOW;
bool lastButton2State = LOW;
unsigned long lastDebounceTime1 = 0;
unsigned long lastDebounceTime2 = 0;

// Function to send color data to the LEDs
void sendColorData() {
  for (int i = 0; i < NUM_LEDS; i++) {
    SPI_transfer(leds[i].r);
    SPI_transfer(leds[i].g);
    SPI_transfer(leds[i].b);
  }
}

char* readStringUntil(char terminator) {
  static char buffer[BUFFER_SIZE]; // Static buffer to hold the incoming characters
  int index = 0; // Index to keep track of the buffer position

  while (true) {
    if (Serial0_available()) {
      char c = Serial0_read();
      if (c == terminator) {
        break;
      }
      if (index < BUFFER_SIZE - 1) { // Ensure we don't overflow the buffer
        buffer[index++] = c;
      }
    }
  }
  buffer[index] = '\0'; // Null-terminate the C-string
  return buffer;
}

void parseString(const char* input, int* val1, int* val2, int* val3, int* val4) {
// Initialize pointers to traverse the input string
  const char* ptr = input;
  *val1 = 0;
  *val2 = 0;
  *val3 = 0;
  *val4 = 0;

// Parse the first integer
  while (*ptr >= '0' && *ptr <= '9') {
    *val1 = *val1 * 10 + (*ptr - '0');
    ptr++;
  }

// Skip the space
  if (*ptr == ' ') {
    ptr++;
  }

// Parse the second integer
  while (*ptr >= '0' && *ptr <= '9') {
    *val2 = *val2 * 10 + (*ptr - '0');
    ptr++;
  }

// Skip the space
  if (*ptr == ' ') {
    ptr++;
  }

// Parse the third integer
  while (*ptr >= '0' && *ptr <= '9') {
    *val3 = *val3 * 10 + (*ptr - '0');
    ptr++;
  }

// Skip the space
  if (*ptr == ' ') {
    ptr++;
  }

// Parse the fourth integer
  while (*ptr >= '0' && *ptr <= '9') {
    *val4 = *val4 * 10 + (*ptr - '0');
    ptr++;
  }
}

void setup() {
  // Initialize SPI
  SPI_begin();
  SPI_beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0)); // SPI_CLOCK_DIV16 SPI_MODE3
  // Initialize Serial0
  Serial0_begin(19200);

  // Initialize the LED colors to off
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i].r = 0;
    leds[i].g = 0;
    leds[i].b = 0;
  }

  // Send initial color data to the LEDs
  sendColorData();

  // Initialize button pins
  pinMode(BUTTON1_PIN, INPUT);
  pinMode(BUTTON2_PIN, INPUT);
}

void loop() {
  // Check if data is available on Serial0
  if (Serial0_available() > 0) {
    // Read the input data
//    String input = Serial.readStringUntil('\n');
    char* input = readStringUntil(';');

    // Parse the input data
    int ledIndex;
    int r, g, b;
//    sscanf(input.c_str(), "%d %d %d %d", &ledIndex, &r, &g, &b);
    parseString(input, &ledIndex, &r, &g, &b);

    // Update the LED color
    if (ledIndex >= 0 && ledIndex < NUM_LEDS) {
      leds[ledIndex].r = r;
      leds[ledIndex].g = g;
      leds[ledIndex].b = b;

      // Send the updated color data to the LEDs
      sendColorData();
    }
  }

  // Read the state of button 1
  bool reading1 = digitalRead(BUTTON1_PIN);
  if (reading1 != lastButton1State) {
    lastDebounceTime1 = millis();
  }
  if ((millis() - lastDebounceTime1) > DEBOUNCE_TIME) {
    if (reading1 != button1State) {
      button1State = reading1;
      if (button1State == HIGH) {
        Serial0_println("Button 1 pressed");
      } else {
        Serial0_println("Button 1 released");
      }
    }
  }
  lastButton1State = reading1;

  // Read the state of button 2
  bool reading2 = digitalRead(BUTTON2_PIN);
  if (reading2 != lastButton2State) {
    lastDebounceTime2 = millis();
  }
  if ((millis() - lastDebounceTime2) > DEBOUNCE_TIME) {
    if (reading2 != button2State) {
      button2State = reading2;
      if (button2State == HIGH) {
        Serial0_println("Button 2 pressed");
      } else {
        Serial0_println("Button 2 released");
      }
    }
  }
  lastButton2State = reading2;
}
