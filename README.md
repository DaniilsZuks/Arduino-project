# Arrow Memory

## Concept
It is a memory game that allows you to test your memory skills. The LCD shows 
a sequence of arrows one at a time. You repeat the sequence with the joystick. 
Every round adds one arrow, and one mistake ends the game with a low tone from 
the buzzer. Tilt the tilt switch to start a new game, and dim lights to mute 
the sound at night. A green LED shows your turn and a red LED shows game over. 
The Node-RED dashboard shows the live game and the light level, keeps your results, 
and lets you change the difficulty and the joystick sensitivity. The data shows 
whether you are really improving, not just what your last score was.

## Tier
Tier 2

Tier 1
2 or more sensors (LDR, tilt switch)
Outputs that react to sensor data (game starts on tilt, buzzer muted in the dark, LCD, LEDs follow the game state)
Arduino sends data over serial
Node-RED validates messages
Chart (round reached per game, light history) and gauge (light level)
2 or more live statistics
Threshold alert (night mode warning, new high score)
Raw LDR value (0 to 1023) 
Arduino code with functions

Tier 2
3 or more inputs (joystick, LDR, tilt switch), joystick is new
2 or more dashboard controls (start game, difficulty)
Adjustable thresholds (joystick sensitivity, dark level)
Richer statistics (rolling average, best round with timestamp) with a reset button
2 or more dashboard pages
Custom HTML/CSS (game status banner)

## How the game works
1. Tilt the tilt switch. The LCD shows "Round 1 watch" and the first arrow.
2. Watch the arrows. They appear one at a time on the LCD.
3. The LCD says "Your turn" and the green LED lights up. Repeat the arrows
   with the joystick, one push per arrow. Let the stick return to the centre
   between pushes.
4. If the whole sequence is correct, the next round starts with one more arrow.
5. One wrong push ends the game. The red LED lights up, the buzzer plays a low
   tone, and the LCD shows your score (the last round you completed).
6. Tilt again to start a new game. The maximum is 30 rounds.

## Live statistics
1. Games played: shows how much you practise.
2. Best round with timestamp: shows your record and when you set it.
3. Rolling average of the last 5 games: shows if you are improving or
   just had a lucky game.
A reset button clears all of them.

## Hardware
Arduino Uno R3 with:
* LDR on A0 (voltage divider with a 10k resistor)
* Joystick: X axis on A1, Y axis on A2
* Tilt switch on D9 (other leg to GND, internal pull up resistor)
* Passive buzzer on D6
* Green LED on D7 and red LED on D8, each with a 220 ohm resistor
* LCD1602 (parallel, 4 bit mode): RS on D12, E on D11, D4 to D7 on D5, D4, D3, D2.
  Contrast is set with a potentiometer on the V0 pin.
The joystick module is mounted with its pins on the left. In this position the
X axis gives up and down, and the Y axis gives left and right, so the code
reads the axes accordingly.

## How to run
Libraries: LiquidCrystal (built in to the Arduino IDE)
Board: Arduino Uno R3, 9600 baud
COM port: (fill in, for example COM3)
Node-RED nodes: node-red-dashboard, node-red-node-serialport
1. Wire the setup as in /docs and upload /arduino/arduino.ino.
2. Close the Arduino Serial Monitor so the port is free.
3. Import /node-red/flows.json, set the COM port in the serial node, deploy.
4. Open http://localhost:1880/ui

## Message format
Arduino to Node-RED:
Status, once per second:
S,<ldr 0 to 1023>,<tilt 0 or 1>,<state I, S, P or O>,<round 0 to 30>
Example: S,512,0,P,4
State: I = idle, S = showing sequence, P = player turn, O = game over
Regex: ^S,(\d{1,4}),([01]),([ISPO]),(\d{1,2})$

Result, once when a game ends:
R,<score 0 to 30>
Example: R,7
Regex: ^R,(\d{1,2})$

Node-RED to Arduino (one command per line):
G,1             start a new game
V,<200 to 1500> time each arrow is shown, in ms (difficulty), default 600
H,<100 to 450>  joystick sensitivity: how far from the centre counts as a direction, default 250
D,<0 to 1023>   dark level: below this the buzzer is muted, default 110

The Arduino ignores any command that does not look like one letter, a comma
and a number, and limits every value to its allowed range.

Conversion: the ADC is 10 bit, so 2^10 = 1024 steps (0 to 1023) over 0 to 5 V.
LDR percentage = raw / 1023 * 100.
Joystick: each axis also reads 0 to 1023 with the centre near 512. Pushing
further than 512 plus or minus the sensitivity counts as a direction.

## Code structure
The sketch is a small state machine (IDLE, SHOW, PLAY, OVER) and uses millis()
instead of delay(), so the serial messages and the joystick keep working while
the arrows are shown.
* readSensors(), readDirection(): inputs
* showArrow(), showPlayProgress(), playTone(): outputs
* startGame(), startShow(), startPlay(), endGame(): game flow
* updateShow(), updatePlay(), checkTiltStart(): called from loop()
* sendStatus(), readCommands(): serial communication

