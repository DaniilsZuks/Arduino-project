#include <LiquidCrystal.h>

// Pins
const uint8_t PIN_LDR       = A0;
const uint8_t PIN_JOY_X     = A1;
const uint8_t PIN_JOY_Y     = A2;
const uint8_t PIN_TILT      = 9;
const uint8_t PIN_BUZZER    = 6;
const uint8_t PIN_LED_GREEN = 7;
const uint8_t PIN_LED_RED   = 8;

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

//Constants
const uint8_t MAX_ROUNDS = 30;
const unsigned long STATUS_INTERVAL = 1000;  // ms between status messages
const unsigned long GAP_TIME = 300;          // pause between arrows (ms)
const unsigned long OVER_LOCK = 1500;        // tilt ignored after game over (ms)
const int TONES[4] = {440, 523, 659, 784};   // up, down, left, right

//LCD characters: 0 up, 1 down, 2 left, 3 right
byte ARROWS[4][8] = {
  {B00100, B01110, B10101, B00100, B00100, B00100, B00100, B00000},
  {B00100, B00100, B00100, B00100, B10101, B01110, B00100, B00000},
  {B00000, B00100, B01000, B11111, B01000, B00100, B00000, B00000},
  {B00000, B00100, B00010, B11111, B00010, B00100, B00000, B00000}
};

//Settings 
unsigned long showTime = 600;  // ms each arrow is shown (V command)
int joyThreshold = 250;        // distance from centre 512 (H command)
int darkLevel = 300;           // raw LDR below this mutes the sound (D command)

//Game state
enum State { IDLE, SHOW, PLAY, OVER };
const char STATE_CHARS[] = {'I', 'S', 'P', 'O'};

// Sensor values 
int ldrValue = 0;
bool tilted = false;
bool wasTilted = false;

String inputLine = "";

// Inputs 
void readSensors() {
  ldrValue = analogRead(PIN_LDR);
  wasTilted = tilted;
  tilted = (digitalRead(PIN_TILT) == LOW);  // flip if your switch works the other way
}

// Returns -1 for centre, 0 up, 1 down, 2 left, 3 right
int readDirection() {
  int dx = analogRead(PIN_JOY_X) - 512;
  int dy = analogRead(PIN_JOY_Y) - 512;
  if (abs(dx) < joyThreshold || abs(dy) < joyThreshold) return -1;
  if (abs(dx) > abs(dy)) return (dx > 0) ? 3 : 2;
  return (dy > 0) ? 1 : 0;  // swap 0 and 1 if up and down feel reversed
}

//Outputs 