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
int joyThreshold = 250; // how far needs to move to register distance from centre 512 (H command)
int darkLevel = 110; // raw LDR below this mutes the sound (D command)

//Game state
enum State { IDLE, SHOW, PLAY, OVER }; //e-assign actions to int, IDLE = 0 = I, node-red sees it live
const char STATE_CHARS[] = {'I', 'S', 'P', 'O'};
State state = IDLE; //current game state, idle waiting to start 
uint8_t sequence[MAX_ROUNDS]; // array of rounds, 0=up, 1=down...
uint8_t roundNr = 0; // number of arrows in current round
uint8_t showIndex = 0; // next arrow to show
uint8_t playIndex = 0; // next arrow the player must repeat
uint8_t score = 0; // rounds completed
bool arrowOn = false; //is arrwo visible or not
bool joyCentred = true; //prevent counting same move as multiple ones when holding to side
unsigned long stateStart = 0; // timer for the current state, when the game changes its state, control the arrow timing
unsigned long lastStatus = 0;//when arduino last sent info to node-red, how frequently Arduino sends information to node-red

//Sensor values
int ldrValue = 0; //ldr read
bool tilted = false; //is tilt switch currently activated
bool wasTilted = false; //whether the tilt switch was activated during the previous sensor reading
//Allows to track changes in position
//State 
void setState(State newState) { //new function setState
 state = newState; //sets newState to state
 stateStart = millis(); //saves time since arduino started running, used by updateShow() to control arrow timing
 digitalWrite(PIN_LED_GREEN, newState == PLAY); // green during players turn, true = HIGH
 digitalWrite(PIN_LED_RED, newState == OVER); // red after game over, 
}

// Inputs
void readSensors() {
 ldrValue = analogRead(PIN_LDR);
 wasTilted = tilted; //saves the previous condition
 tilted = (digitalRead(PIN_TILT) == LOW); // read the switch again and update its current condition, where low means tilted
}

// Returns -1 for centre, otherwise DIR_UP, DIR_DOWN, DIR_LEFT or DIR_RIGHT
int readDirection() {
 int dx = analogRead(PIN_JOY_X) - 512; //subtract 512 so that the centre becomes approximately zero
 int dy = analogRead(PIN_JOY_Y) - 512;
 
 if (abs(dx) < joyThreshold && abs(dy) < joyThreshold) return -1; //abs = only positive

 // Pins are on the left: physical Up/Down reads on X, Left/Right reads on Y
 if (abs(dx) > abs(dy)) { //is dx is stronger, means joystic movement up or down
 // Swapped Up and Down
 return (dx > 0) ? DIR_DOWN : DIR_UP; //if dx > 0 returns down, otherwise returns up
 } else { //if dy is stronger, means joystic movement left or right
 // Swapped Left and Right
 return (dy > 0) ? DIR_LEFT : DIR_RIGHT;//if dy > 0 returns left, otherwise returns right
 }
}

//Outputs
void playTone(int freq, unsigned int ms) {
 if (ldrValue >= darkLevel) tone(PIN_BUZZER, freq, ms); // muted in the dark
}

void showArrow(uint8_t dir) { //showing direction arrow
 lcd.setCursor(7, 1); //positionig on col 7, row 1
 lcd.print(ARROW_CHARS[dir]);
}

void clearArrow() {
 lcd.setCursor(7, 1); //removes an arrow from the same position where the arrow was displayed
 lcd.print(' ');//prints nothing to clear
}

void showPlayProgress() {
 lcd.setCursor(0, 1); // place a cursor
 lcd.print(playIndex); //displays the number of arrows the player has already repeated
 lcd.print('/');
 lcd.print(roundNr); //the total number of arrows in the current round
 lcd.print(" "); // spaces wipe old digits
}

//Game flow
void startShow() {
 setState(SHOW); //changes the game state to show
 showIndex = 0; //from the first arrow
 arrowOn = false; //starts with no arrow visible
 lcd.clear();
 lcd.print("Round ");
 lcd.print(roundNr); //displays round number
 lcd.print(" watch");
}

void startPlay() {
 setState(PLAY); //state to play
 playIndex = 0; //checking answers from the first arrow
 joyCentred = false; // have to release the stick first
 lcd.clear();
 lcd.print("Your turn");
 showPlayProgress(); //
}

void startGame() {
 roundNr = 1; //first round begins
 score = 0; // score is reset to 0
 sequence[0] = random(4); // random num from 0 to 3,the first arrow
 startShow(); //function that displays an arrow
}

void endGame() { //runs if player looses or gets to max score
 setState(OVER);
 Serial.print("R,"); //Sends the text R, through the serial connection, this tells node-red that the arduino is sending a final result
 Serial.println(score); //sends score like R,3
 playTone(200, 400); // buzzer plays only when game is over
 lcd.clear();
 lcd.print("Game over");
 lcd.setCursor(0, 1); //cursor to the second line, where prints score
 lcd.print("Score: ");
 lcd.print(score);
}

// Shows the arrows one by one without delay
void updateShow() { //function for updating the arrow display
 unsigned long wait = arrowOn ? showTime : GAP_TIME; //if arrow is ON wait equal to showTime, otherwise GAP_TIME
 if (millis() - stateStart < wait) return; // not time yet
 stateStart = millis(); //updates the timer to the current time

 if (arrowOn) { // the arrow was visible, hide it
 clearArrow(); //clears it
 arrowOn = false;
 } else if (showIndex < roundNr) { // checks whether there are more arrows to show
 showArrow(sequence[showIndex]); //displays the next arrow from the sequence array
 showIndex++; //increases the amount of arrows needs to show next round
 arrowOn = true; //arrow is visible
 } else { // all arrows shown, starts players turn
 startPlay();
 }
}

void handleGuess(int dir) { //checks whether the player presses the correct direction
 if (dir != sequence[playIndex]) { // wrong move
 endGame();
 return;
 }
 playIndex++; //position in the list of next arrow
 showPlayProgress();
 if (playIndex < roundNr) return; // waits every time, when there are more arrows to repeat

 score = roundNr; // updates the score to match the completed round
 if (roundNr >= MAX_ROUNDS) { //if player reached the rounds limit
 endGame();
 return;
 }
 roundNr++; //increases round number
 sequence[roundNr - 1] = random(4); // add one new arrow, -1 because arrow position starts at 0
 startShow(); //shows new longer sequence
 
}

void updatePlay() {
 int dir = readDirection(); //reads directions from joystick
 if (dir == -1) {
 joyCentred = true;
 } else if (joyCentred) { // if joystic is not centered, checks whether was previously centered, so one joystic push counts as one answer
 joyCentred = false;
 handleGuess(dir); //sends answer to check function
 }
} 

void checkTiltStart() {
 bool tiltEdge = tilted && !wasTilted; // the switch is currently activated and wasnt previously activated
 if (tiltEdge && (state == IDLE || state == OVER)) startGame();//tilt switch must have been activated
}

//SNode-red communication
void sendStatus() {
 Serial.print("S,"); 
 Serial.print(ldrValue);//ldr status message
 Serial.print(',');
 Serial.print(tilted ? 1 : 0);//if is tilted sends 1, else 0
 Serial.print(',');
 Serial.print(STATE_CHARS[state]); //sends the current game state as a letter
 Serial.print(',');
 Serial.println(roundNr); //sends the current round number and finishes the message with a new line
}


//Receiving from Node-red
void readCommands() {
 if (Serial.available() == 0) return; //checks whether the Arduino has received any serial information, 0 means no data and stops function
 String line = Serial.readStringUntil('\n'); //reads and saves incoming information until it reaches a new line \n
 line.trim(); //prevents unwanted spaces from causing problems
 if (line.length() < 3 || line.charAt(1) != ',') return; //checks whether the incoming message has the correct basic format like V,800

 char cmd = line.charAt(0); //reads and saves the first char of the message
 long value = line.substring(2).toInt();//extracts and saves the number from the command
 switch (cmd) {
 case 'G': if (value == 1) startGame(); break; //to end the game
 case 'V': showTime = constrain(value, 50, 1500); break;//set min and max arrow show time per arrow
 case 'H': joyThreshold = constrain(value, 100, 450); break;//set joystic sensitivity
 case 'D': darkLevel = constrain(value, 0, 1023); break;//set ldr value to controll the buzzer
 }
}

//Main 
void setup() { //prepares all the components before the game begins
 Serial.begin(9600); //communication 9600 bits per second
 Serial.setTimeout(50); //set the waiting time for reading incoming serial information to 50 milliseconds
 lcd.begin(16, 2); //lcd scrren initialization, 16 col and 2 rows
 pinMode(PIN_TILT, INPUT_PULLUP); //high when not activated, low when activated
 pinMode(PIN_LED_GREEN, OUTPUT);
 pinMode(PIN_LED_RED, OUTPUT);
 pinMode(PIN_BUZZER, OUTPUT);
 randomSeed(analogRead(A5)); // A5 is not connected, so it reads noise
 
}

void loop() { //automatically repeats everything inside it forever while the board is running
 readSensors(); //LDR and tilt
 readCommands(); //checks whether Node-RED has sent any new commands
 checkTiltStart(); //checks whether the tilt switch has just been activated
 if (state == SHOW) updateShow(); //checks whether the current game state is SHOW
 else if (state == PLAY) updatePlay(); //checks whether the current game state is PLAY
 if (millis() - lastStatus >= STATUS_INTERVAL) { //checks whether one second has passed since the last status message
 lastStatus = millis(); //updates the time of the last status message
 sendStatus(); //sends the current sensor readings, game state and round number to Node-RED
 }
}