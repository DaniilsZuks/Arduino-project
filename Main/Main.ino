// Arrow Memory game - WIP
// still need to finish node-red commands and fix buzzer??

#include <LiquidCrystal.h>

// Pins
int ldrPin = A0;
int joyX = A1;
int joyY = A2;
int tiltPin = 9;
int buzzer = 6;
int greenLed = 7;
int redLed = 8;


LiquidCrystal lcd(12, 11, 5, 4, 3, 2); 

// directions: 0=up, 1=down, 2=left, 3=right
char arrows[4] = {'^', 'v', '<', '>'};
int notes[4] = {440, 523, 659, 784};

int sequence[30];
int roundNr = 0;
int showIndex = 0;
int playIndex = 0;
int score = 0;

// settings
unsigned long showTime = 600;
int joyThreshold = 250;
int darkLevel = 300;

// states: 0 = IDLE, 1 = SHOW, 2 = PLAY, 3 = OVER
int state = 0; 

bool arrowOn = false;
bool joyCentred = true;
unsigned long stateStart = 0;
unsigned long lastStatus = 0;

int ldrValue = 0;
bool tilted = false;
bool wasTilted = false;

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  
  pinMode(tiltPin, INPUT_PULLUP);
  pinMode(greenLed, OUTPUT);
  pinMode(redLed, OUTPUT);
  pinMode(buzzer, OUTPUT);
  
  
  
  lcd.clear();
  lcd.print("Arrow Memory");
  lcd.setCursor(0, 1);
  lcd.print("Tilt to start");
}

void loop() {
  // read sensors
  ldrValue = analogRead(ldrPin);
  wasTilted = tilted;
  tilted = (digitalRead(tiltPin) == LOW);

  readCommands();

  // check tilt to start
  if (tilted && !wasTilted) {
    if (state == 0 || state == 3) {
      startGame();
    }
  }

  // state machine
  if (state == 1) {
    updateShow();
  } 
  else if (state == 2) {
    updatePlay();
  }

  // send status every second
  if (millis() - lastStatus >= 1000) {
    lastStatus = millis();
    Serial.print("S,");
    Serial.print(ldrValue);
    Serial.print(",");
    Serial.print(tilted);
    Serial.print(",");
    Serial.print(state); 
    Serial.print(",");
    Serial.println(roundNr);
  }
}

int readDirection() {
  int dx = analogRead(joyX) - 512;
  int dy = analogRead(joyY) - 512;

  if (abs(dx) < joyThreshold && abs(dy) < joyThreshold) {
    return -1;
  }

  // joystick is sideways
  if (abs(dx) > abs(dy)) {
    if (dx > 0) return 1; // down
    else return 0;        // up
  } else {
    if (dy > 0) return 2; // left
    else return 3;        // right
  }
}

void playTone(int freq, int ms) {
  if (ldrValue >= darkLevel) {
    tone(buzzer, freq, ms);
  }
}

void startGame() {
  roundNr = 1;
  score = 0;
  sequence[0] = random(4);
  
  // start showing
  state = 1;
  stateStart = millis();
  digitalWrite(greenLed, LOW);
  digitalWrite(redLed, LOW);
  
  showIndex = 0;
  arrowOn = false;
  lcd.clear();
  lcd.print("Round ");
  lcd.print(roundNr);
}

void updateShow() {
  unsigned long wait = 300;
  if (arrowOn) wait = showTime;

  if (millis() - stateStart < wait) return;
  stateStart = millis();

  if (arrowOn) {
    lcd.setCursor(7, 1);
    lcd.print(" ");
    arrowOn = false;
  } 
  else if (showIndex < roundNr) {
    int dir = sequence[showIndex];
    lcd.setCursor(7, 1);
    lcd.print(arrows[dir]);
    playTone(notes[dir], 150);
    
    showIndex++;
    arrowOn = true;
  } 
  else {
    // switch to play state
    state = 2;
    stateStart = millis();
    digitalWrite(greenLed, HIGH);
    playIndex = 0;
    joyCentred = false;
    lcd.clear();
    lcd.print("Your turn");
  }
}

void updatePlay() {
  int dir = readDirection();
  
  

  if (dir == -1) {
    joyCentred = true;
  } 
  else if (joyCentred) {
    joyCentred = false;
    
    // check if guess is right
    if (dir != sequence[playIndex]) {
      gameOver();
      return;
    }

    playTone(notes[dir], 100);
    playIndex++;

    
    lcd.setCursor(0, 1);
    lcd.print(playIndex);
    lcd.print("/");
    lcd.print(roundNr);

    if (playIndex >= roundNr) {
      score = roundNr;
      roundNr++;
      sequence[roundNr - 1] = random(4);
      
      
      delay(500); 
      
      state = 1;
      stateStart = millis();
      digitalWrite(greenLed, LOW);
      showIndex = 0;
      arrowOn = false;
      lcd.clear();
      lcd.print("Round ");
      lcd.print(roundNr);
    }
  }
}

void gameOver() {
  state = 3;
  digitalWrite(greenLed, LOW);
  digitalWrite(redLed, HIGH);
  
  Serial.print("R,");
  Serial.println(score);
  
  playTone(200, 400);
  lcd.clear();
  lcd.print("Game over!");
  lcd.setCursor(0, 1);
  lcd.print("Score: ");
  lcd.print(score);
}


void readCommands() {
  if (Serial.available() > 0) {
    String line = Serial.readStringUntil('\n');
    char cmd = line.charAt(0);
    int val = line.substring(2).toInt();

    if (cmd == 'G' && val == 1) {
      startGame();
    }
    else if (cmd == 'V') {
      showTime = val; 
    }
    s
  }
}
