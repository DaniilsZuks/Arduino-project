#include <LiquidCrystal.h>

//  Pins
const uint8_t PIN_LDR = A0;
const uint8_t PIN_JOY_X = A1;
const uint8_t PIN_JOY_Y = A2;
const uint8_t PIN_TILT = 9;
const uint8_t PIN_BUZZER = 6;
const uint8_t PIN_LED_GREEN = 7;
const uint8_t PIN_LED_RED = 8;

LiquidCrystal lcd(12, 11, 5, 4, 3, 2); //3rd pin adjusts contrast

// Directions
const uint8_t DIR_UP = 0, DIR_DOWN = 1, DIR_LEFT = 2, DIR_RIGHT = 3;
const char ARROW_CHARS[4] = {'^', 'v', '<', '>'}; // assign numbers to list values, 0 is up and so on

// Settings 
const uint8_t MAX_ROUNDS = 30;
const unsigned long GAP_TIME = 300; // pause between arrows 
const unsigned long STATUS_INTERVAL = 1000; // ms between status messages, long because 

// Changable values
unsigned long showTime = 600; // for how long each arrow is shown (V command)
int joyThreshold = 250; // distance from centre 512 (H command)
int darkLevel = 110; // raw LDR below this mutes the sound (D command)

//Game state
enum State { IDLE, SHOW, PLAY, OVER }; //assign actions to int, IDLE = 0 = I
const char STATE_CHARS[] = {'I', 'S', 'P', 'O'};
State state = IDLE; //initial state
uint8_t sequence[MAX_ROUNDS]; // array of rounds, 0=up, 1=down...
uint8_t roundNr = 0; // number of arrows in this round
uint8_t showIndex = 0; // next arrow to show
uint8_t playIndex = 0; // next arrow the player must repeat
uint8_t score = 0; // rounds completed
bool arrowOn = false; //is arrwo visible or not
bool joyCentred = true; //prevent counting same move as multiple ones when holding to side
unsigned long stateStart = 0; // --timer for the current state
unsigned long lastStatus = 0;//--

//Sensor values
int ldrValue = 0;
bool tilted = false;
bool wasTilted = false;

//State 
void setState(State newState) {
 state = newState;
 stateStart = millis();
 digitalWrite(PIN_LED_GREEN, newState == PLAY); // green during your turn
 digitalWrite(PIN_LED_RED, newState == OVER); // red after game over
}

// Inputs
void readSensors() {
 ldrValue = analogRead(PIN_LDR);
 wasTilted = tilted;
 tilted = (digitalRead(PIN_TILT) == LOW); // flip if your switch works the other way
}

// Returns -1 for centre, otherwise DIR_UP, DIR_DOWN, DIR_LEFT or DIR_RIGHT
int readDirection() {
 int dx = analogRead(PIN_JOY_X) - 512;
 int dy = analogRead(PIN_JOY_Y) - 512;
 
 if (abs(dx) < joyThreshold && abs(dy) < joyThreshold) return -1;

 // Pins are on the left: physical Up/Down reads on X, Left/Right reads on Y
 if (abs(dx) > abs(dy)) {
 // Swapped Up and Down
 return (dx > 0) ? DIR_DOWN : DIR_UP;
 } else {
 // Swapped Left and Right
 return (dy > 0) ? DIR_LEFT : DIR_RIGHT;
 }
}

//Outputs
void playTone(int freq, unsigned int ms) {
 if (ldrValue >= darkLevel) tone(PIN_BUZZER, freq, ms); // muted in the dark
}

void showIdleScreen() {
 lcd.clear();
 lcd.print("Arrow Memory");
 lcd.setCursor(0, 1);
 lcd.print("Tilt to start");
}

void showArrow(uint8_t dir) {
 lcd.setCursor(7, 1);
 lcd.print(ARROW_CHARS[dir]);
}

void clearArrow() {
 lcd.setCursor(7, 1);
 lcd.print(' ');
}

void showPlayProgress() {
 lcd.setCursor(0, 1);
 lcd.print(playIndex);
 lcd.print('/');
 lcd.print(roundNr);
 lcd.print(" "); // spaces wipe old digits
}

//Game flow
void startShow() {
 setState(SHOW);
 showIndex = 0;
 arrowOn = false;
 lcd.clear();
 lcd.print("Round ");
 lcd.print(roundNr);
 lcd.print(" watch");
}

void startPlay() {
 setState(PLAY);
 playIndex = 0;
 joyCentred = false; // the player must release the stick first
 lcd.clear();
 lcd.print("Your turn");
 showPlayProgress();
}

void startGame() {
 roundNr = 1;
 score = 0;
 sequence[0] = random(4); // the first arrow
 startShow();
}

void endGame() {
 setState(OVER);
 Serial.print("R,");
 Serial.println(score); 
 playTone(200, 400); // buzzer plays only when game is over
 lcd.clear();
 lcd.print("Game over");
 lcd.setCursor(0, 1);
 lcd.print("Score: ");
 lcd.print(score);
}

// Shows the arrows one by one without delay
void updateShow() {
 unsigned long wait = arrowOn ? showTime : GAP_TIME;
 if (millis() - stateStart < wait) return; // not time yet
 stateStart = millis();

 if (arrowOn) { // the arrow was visible, hide it
 clearArrow();
 arrowOn = false;
 } else if (showIndex < roundNr) { // show the next arrow
 showArrow(sequence[showIndex]);
 showIndex++;
 arrowOn = true;
 } else { // all arrows shown
 startPlay();
 }
}

void handleGuess(int dir) {
 if (dir != sequence[playIndex]) { // wrong move
 endGame();
 return;
 }
 playIndex++;
 showPlayProgress();
 if (playIndex < roundNr) return; // more arrows to repeat

 score = roundNr; // the whole sequence was correct
 if (roundNr >= MAX_ROUNDS) {
 endGame();
 return;
 }
 roundNr++;
 sequence[roundNr - 1] = random(4); // add one new arrow
 startShow();
}

void updatePlay() {
 int dir = readDirection();
 if (dir == -1) {
 joyCentred = true;
 } else if (joyCentred) { // one move per push
 joyCentred = false;
 handleGuess(dir);
 }
}

void checkTiltStart() {
 bool tiltEdge = tilted && !wasTilted; // the moment it becomes tilted
 if (tiltEdge && (state == IDLE || state == OVER)) startGame();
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

void readCommands() {
 if (Serial.available() == 0) return;
 String line = Serial.readStringUntil('\n');
 line.trim();
 if (line.length() < 3 || line.charAt(1) != ',') return; 

 char cmd = line.charAt(0);
 long value = line.substring(2).toInt();
 switch (cmd) {
 case 'G': if (value == 1) startGame(); break;
 case 'V': showTime = constrain(value, 200, 1500); break;
 case 'H': joyThreshold = constrain(value, 100, 450); break;
 case 'D': darkLevel = constrain(value, 0, 1023); break;
 }
}

//Main
void setup() {
 Serial.begin(9600);
 Serial.setTimeout(50);
 lcd.begin(16, 2);
 pinMode(PIN_TILT, INPUT_PULLUP);
 pinMode(PIN_LED_GREEN, OUTPUT);
 pinMode(PIN_LED_RED, OUTPUT);
 pinMode(PIN_BUZZER, OUTPUT);
 randomSeed(analogRead(A5)); // A5 is not connected, so it reads noise
 showIdleScreen();
}

void loop() {
 readSensors();
 readCommands();
 checkTiltStart();
 if (state == SHOW) updateShow();
 else if (state == PLAY) updatePlay();
 if (millis() - lastStatus >= STATUS_INTERVAL) {
 lastStatus = millis();
 sendStatus();
 }
}
