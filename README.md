# Arrow Memory

## Concept
Arrow Memory is a 
quick brain workout. The LCD shows a sequence of arrows one at a time. You
repeat the sequence with the joystick. Every round adds one arrow, and one
mistake ends the game with a low tone from the buzzer. Tilt the tilt switch to
start a new game, and dim the lights to mute the sound at night. A
green LED shows your turn and a red LED shows game over. The Node-RED
dashboard shows the live game and the light level, keeps your results, and lets
you change the difficulty. The data shows whetheryou are really improving, 
not just what your last score was.

## Tier
Tier 2

Tier 1
* [ ] 2 or more sensors (LDR, tilt switch)
* [ ] Outputs that react to sensor data (game starts on tilt, buzzer muted in the dark, LCD, LEDs follow the game state)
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
* [ ] Custom HTML/CSS (game status banner)

## How the game works
1. Tilt the tilt switch. The LCD shows "Round 1 watch" and the first arrow.
2. Watch the arrows. They appear one at a time on the LCD.
3. The LCD says "Your turn" and the green LED lights up. Repeat the arrows
   with the joystick, one push per arrow. Let the stick return to the centre
   between pushes.
4. If the whole sequence is correct, the next round starts with one more arrow.
5. One wrong push ends the game. The red LED lights up, the buzzer plays a low
   tone (unless it is dark), and the LCD shows your score, which is the last
   round you completed.
6. Tilt again, or press Start on the dashboard, to play a new game. The
   maximum is 30 rounds.

## Live statistics
1. Light level chart: from 0 to 100 percents
2. Light chart: shows light changing
3. Mode: Day mode with sound on, or night one with no sound
4. Orientation of switch: tilted or not
5. Chart with time and score
6. Game state: showing whether is it my turn to play and number of current round

## Hardware
Arduino Uno R3 with:
* LDR on A0 (voltage divider with a 10k resistor)
* Joystick: X axis on A1, Y axis on A2
* Tilt switch on D9 (other leg to GND, internal pull up resistor)
* Passive buzzer on D6
* Potentiometr to LCD1602
* Green LED on D7 and red LED on D8, each with a 220 ohm resistor
* LCD1602 (parallel, 4 bit mode): RS on D12, E on D11, D4 to D7 on D5, D4, D3, D2.
  Contrast is set with a potentiometer on the V0 pin.
The joystick module is mounted with its pins on the left. In this position the
X axis gives up and down, and the Y axis gives left and right, so the code
reads the axes accordingly.

## How to run
Libraries: LiquidCrystal (built in to the Arduino IDE)
Board: Arduino Uno R3, 9600 baud
COM port: COM4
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
G,1              start a new game
V,<50 to 1500>   time each arrow is shown, in ms (difficulty), default 600
H,<100 to 450>   joystick sensitivity: how far from the centre counts as a direction, default 250
D,<0 to 1023>    dark level: below this the buzzer is muted, default 110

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
* setState(), startGame(), startShow(), startPlay(), endGame(): game flow
* updateShow(), updatePlay(), handleGuess(), checkTiltStart(): called from loop()
* sendStatus(), readCommands(): serial communication

## Process and reflection

Plan versus what happened:
I started with a smart vault: code entry, a servo lock and a lockout after 3
failed tries. While planning the parts and the code, I decided it was too big
for the time I had, so I switched to a memory game that still was way too complicated 
for mee. The first design of the sketch was also bigger, due to custom pixel arrows on the 
LCD, a tone and an LED flash for every arrow. I simplified it to plain arrow characters, 
LEDs that follow the game state and one tone at game over. 

Biggest problems:
1. The LCD showed only a row of dark blocks on the top line while the backlight
   was on. That means the screen has power but never received its start
   commands. I checked the power pins, the contrast and
   tested the screen alone with a minimal sketch.
2. The joystick directions did not match the arrows. The module is mounted with
   its pins on the left, so the X axis reads up and down and the Y axis reads
   left and right, and my first versions of readDirection() had the signs the
   wrong way. I tested each direction on the breadboard and fixed the signs in
   the code.
3. The dark level for muting the buzzer started at 300 and I changed it to 110
   because lights in my room were too dull.

What I learned:
A state machine with millis() keeps everything responsive, how to connect Node-RED with 
Arduino(Node-RED communication), trained to use void functions, wiring Arduino components.

What I would do differently:
Start the repository on day one and commit after every component, test each
component alone before combining them, draw the wiring diagram before wiring,
and write these notes while building instead of at the end.

## Sources and tools used
* Arduino reference, LiquidCrystal examples, Node-RED documentation, YouTube
  videos, Reddit posts
* Claude (AI assistant): helped debug the code, LCD and
  the joystick, solve connectivity issues with Arduino and Node-RED
* Links to YouTube videos:
1. https://www.youtube.com/watch?v=ryEFNy1E_LU
2. https://www.youtube.com/watch?v=s_-nIgo71_w&t=238s
3. https://www.youtube.com/watch?v=9z5FsTzYWE4&t=579s
4. https://www.youtube.com/watch?v=ryEFNy1E_LU&list=PLogiUurtMYtQMeN9qhBmYJJHxI9gOcwBT
* Links to Reddit posts:
1. https://www.reddit.com/r/arduino/comments/1ad9uok/i_need_help_with_the_joystick_code/
2. https://www.reddit.com/r/arduino/wiki/faq/#wiki_why_is_my_lcd_displaying_black_squares_or_nothing_at_all.3F
