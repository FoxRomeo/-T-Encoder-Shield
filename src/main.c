#include "./lib/SPI.h"

// Define the number of LEDs
#define NUM_LEDS 7

// Define the SPI pins
#define DATA_PIN P1.5   // 11
#define CLOCK_PIN P1.7  // 13

// Define the button pins
#define BUTTON1_PIN P1.4  // 2
#define BUTTON2_PIN P3.2  // 3

// Define the debounce time in milliseconds
#define DEBOUNCE_TIME 50

// Define the LED color structure
struct RGB {
  uint8_t r;
  uint8_t g;
  uint8_t b;
};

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
    SPI.transfer(leds[i].r);
    SPI.transfer(leds[i].g);
    SPI.transfer(leds[i].b);
  }
}

void setup() {
  // Initialize SPI
  SPI.begin();
  SPI.setBitOrder(MSBFIRST);
  SPI.setDataMode(SPI_MODE0);
  SPI.setClockDivider(SPI_CLOCK_DIV16);

  // Initialize Serial0
  Serial.begin(9600);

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
  if (Serial.available() > 0) {
    // Read the input data
//    String input = Serial.readStringUntil('\n');
    String input = Serial.readStringUntil(';');

    // Parse the input data
    int ledIndex;
    int r, g, b;
//    sscanf(input.c_str(), "%d %d %d %d", &ledIndex, &r, &g, &b);
    sscanf(input.c_str(), "%d %d %d %d;", &ledIndex, &r, &g, &b);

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
        Serial.println("Button 1 pressed");
      } else {
        Serial.println("Button 1 released");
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
        Serial.println("Button 2 pressed");
      } else {
        Serial.println("Button 2 released");
      }
    }
  }
  lastButton2State = reading2;
}
