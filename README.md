# Arrow Memory

## Concept
Arrow Memory is a small memory game for anyone who wants a
quick brain workout. The LCD shows a sequence of arrows one at a time, each
with a short buzzer tone. You repeat the sequence with the joystick. Every
round adds one arrow, and one mistake ends the game. Tilt the tilt switch to
start a new game, and cover the light sensor to mute the sound at night. The
Node-RED dashboard shows the live game and the light level, keeps your
results, and lets you change the difficulty and the joystick sensitivity. The
data shows whether you are really improving, not just what your last score was.

## Tier
Tier 2

Tier 1
* [ ] 2 or more sensors (LDR, tilt switch)
* [ ] Outputs that react to sensor data (buzzer mutes in the dark, game starts on tilt, LCD, LEDs)
* [ ] Arduino sends data over serial
* [ ] Node-RED validates messages, malformed ones are ignored
* [ ] Chart (round reached per game, light history) and gauge (light level)
* [ ] 2 or more live statistics
* [ ] Threshold alert (night mode warning, new high score)
* [ ] Raw LDR value (0 to 1023) next to the percentage, with explanation
* [ ] Clean, commented Arduino code with functions

Tier 2
* [ ] 3 or more inputs (joystick, LDR, tilt switch), joystick is new
* [ ] 2 or more dashboard controls (start game, difficulty)
* [ ] Adjustable thresholds (joystick sensitivity, dark level)
* [ ] Richer statistics (rolling average, best round with timestamp) with a reset button
* [ ] 2 or more dashboard pages
* [ ] Custom HTML/CSS (big arrow display and score banner)

## Live statistics
1. Games played: shows how much you practise.
2. Best round with timestamp: shows your record and when you set it.
3. Rolling average of the last 5 games: shows if you are improving or
   just had a lucky game.
A reset button clears all of them.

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
S,<ldr 0 to 1023>,<tilt 0 or 1>,<state I, S, P or O>,<round 0 to 99>
Example: S,512,0,P,4
State: I = idle, S = showing sequence, P = player turn, O = game over
Regex: ^S,(\d{1,4}),([01]),([ISPO]),(\d{1,2})$

Result, once when a game ends:
R,<round reached 0 to 99>
Example: R,7
Regex: ^R,(\d{1,2})$

Node-RED to Arduino:
G,1             start a new game
V,<200 to 1500> time each arrow is shown, in ms (difficulty)
H,<100 to 450>  joystick sensitivity: how far from the centre counts as a direction
D,<0 to 1023>   dark level: below this the sound is muted

Conversion: the ADC is 10 bit, so 2^10 = 1024 steps (0 to 1023) over 0 to 5 V.
LDR percentage = raw / 1023 * 100.
Joystick: each axis also reads 0 to 1023 with the centre near 512. Pushing
further than 512 plus or minus the sensitivity counts as a direction.

## Process and reflection
Plan:
What happened:
Biggest problem and solution:
What I would do differently:

## Sources and tools used
* Arduino reference, LiquidCrystal examples, Node-RED documentation
* Claude (AI assistant) for planning and debugging
* (add anything else you used)
