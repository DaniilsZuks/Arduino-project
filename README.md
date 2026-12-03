# Dark Vault

## Concept
Dark Vault is a small desktop safe for people who share a room and want to
know if anyone has touched their stuff. A servo locks the box. A tilt switch
detects shaking, and a light sensor(LDR) reacts when the lid is opened.
A buzzer and LED warn you, and a button disables the alarm. The Node-RED dashboard
displays the current status in real time, counts the number of times the lid has been opened and the duration it was open, and allows
to lock the box and set the light threshold. 

## Tier
Tier 2

Tier 1
* [ ] 2 sensors (LDR, tilt switch)
* [ ] output that reacts (servo, buzzer, LED)
* [ ] Serial data validated using regular expressions; invalid messages are ignored
* [ ] Chart and indicator
* [ ] 2 or more real time statistics
* [ ] Threshold alert
* [ ] LDR raw value (0 to 1023) next to the percentage, with an explanation
* [ ] Clean code with comments and functions

Tier 2
* [ ] 3 inputs (LDR, tilt switch, button); tilt sensor is new
* [ ] 2 dashboard controls(lock switch, threshold slider)
* [ ] Adjustable threshold
* [ ] More detailed statistics (lid openings, time spent open) with a reset button
* [ ] 2 dashboard pages
* [ ] Custom HTML/CSS banner
