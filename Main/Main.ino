#include <LiquidCrystal.h>

//Pins 
const uint8_t PIN_LDR       = A0;
const uint8_t PIN_JOY_X     = A1;
const uint8_t PIN_JOY_Y     = A2;
const uint8_t PIN_TILT      = 9;
const uint8_t PIN_BUZZER    = 6;
const uint8_t PIN_LED_GREEN = 7;  // 
const uint8_t PIN_LED_RED   = 8;  // 

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

//Constants
const unsigned long STATUS_INTERVAL = 1000;  // ms between status messages
const int JOY_THRESHOLD = 250;               // distance from centre 512 (hard coded for now)
const int DARK_LEVEL = 300;                  // raw LDR below this mutes the sound
const int TONES[4] = {440, 523, 659, 784};   // up, down, left, right

// Custom LCD characters: 0 up, 1 down, 2 left, 3 right
byte ARROWS[4][8] = {
  {B00100, B01110, B10101, B00100, B00100, B00100, B00100, B00000},
  {B00100, B00100, B00100, B00100, B10101, B01110, B00100, B00000},
  {B00000, B00100, B01000, B11111, B01000, B00100, B00000, B00000},
  {B00000, B00100, B00010, B11111, B00010, B00100, B00000, B00000}
};

//Game state (only the start is used so far) 
enum State { IDLE, SHOW, PLAY, OVER };
const char STATE_CHARS[] = {'I', 'S', 'P', 'O'};
State state = IDLE;
uint8_t roundNr = 0;
unsigned long lastStatus = 0;
int lastDir = -1;

//Sensor values 
int ldrValue = 0;
bool tilted = false;

//Inputs
void readSensors() {
  ldrValue = analogRead(PIN_LDR);
  tilted = (digitalRead(PIN_TILT) == LOW);  // flip if your switch works the other way
}

// Returns -1 for centre, 0 up, 1 down, 2 left, 3 right
int readDirection() {
  int dx = analogRead(PIN_JOY_X) - 512;
  int dy = analogRead(PIN_JOY_Y) - 512;
  if (abs(dx) < JOY_THRESHOLD && abs(dy) < JOY_THRESHOLD) return -1;
  if (abs(dx) > abs(dy)) return (dx > 0) ? 3 : 2;
  return (dy > 0) ? 1 : 0;  // swap 0 and 1 if up and down feel reversed
}

//Outputs
void playTone(int freq, unsigned int ms) {
  if (ldrValue >= DARK_LEVEL) tone(PIN_BUZZER, freq, ms);  // muted in the dark
}

void showIdleScreen() {
  lcd.clear();
  lcd.print("Arrow Memory");
  lcd.setCursor(0, 1);
  lcd.print("Joystick test");
}

void showArrow(uint8_t dir) {
  lcd.setCursor(7, 1);
  lcd.write(byte(dir));
  playTone(TONES[dir], 150);
}

void clearArrow() {
  lcd.setCursor(7, 1);
  lcd.print(' ');
}

//Temp test, remove it when the game flow is done 
void showDirectionTest() {
  int dir = readDirection();
  if (dir != lastDir) {  // only react when the direction changes
    lastDir = dir;
    if (dir >= 0) showArrow(dir);
    else clearArrow();
  }
}

//Serial
void sendStatus() {
  Serial.print("S,");
  Serial.print(ldrValue);
  Serial.print(',');
  Serial.print(tilted ? 1 : 0);
  Serial.print(',');
  Serial.print(STATE_CHARS[state]);
  Serial.print(',');
  Serial.println(roundNr);
}

//readCommands() and handleCommand() for G, V, H, D

//Main
void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  for (uint8_t i = 0; i < 4; i++) lcd.createChar(i, ARROWS[i]);
  pinMode(PIN_TILT, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  showIdleScreen();
}

void loop() {
  readSensors();
  showDirectionTest();
  if (millis() - lastStatus >= STATUS_INTERVAL) {
    lastStatus = millis();
    sendStatus();
  }
}