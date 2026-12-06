# Final demonstration checklist


## Car and mode switching

- [ ] Build quality is demo-ready. Secure loose parts and check that the car is stable.
- [ ] Wiring is neat, secure, and clear of moving parts.
- [ ] The car drives 50 cm with no more than 5 cm of sideways drift. Each wheel has its own encoder target, but both receive the same PWM while driving.
- [x] Encoder feedback controls each wheel's stopping distance for forward and reverse movement.
- [x] Measure all four webpage moves on the car (10 cm and 50 cm, forwards and backwards).
- [x] The joystick button switches between joystick and ESP modes.
- [ ] Fix and test the transition out of joystick mode so the last motor output is cleared. Check what happens when the button is pressed during an ESP maneuver. The current move and turn loops delay the mode change until they return.

## Compass and joystick

- [x] Startup records a compass reading and applies it as the offset for subsequent readings.
- [x] Reboot facing true North and verify readings near 0°/360° for North, 90° for East, 180° for South, and 270° for West.
- [x] Joystick position controls motor direction and speed.
- [x] Test forward, reverse, left, right, and neutral with the physical joystick.

## Webpage controls

- [x] The webpage has forward and backward buttons for 10 cm and 50 cm.
- [x] The four Find North, East, South, and West buttons send their target headings to the Mega.
- [X] Verify all four heading buttons point the car in the correct direction.
- [x] The speed text box validates whole numbers from 1 to 100, shows a warning beside the input, and sends valid values over UART. The Mega uses the value for ESP distance moves.
- [X] Verify two valid settings produce different drive speeds and invalid input shows the warning.
- [X] Verify clockwise and counterclockwise turns stay within ±5°. The current shortest-path logic can reverse the requested direction for turns over 180° and treat ±360° as no turn.

## LCD

- [x] Shows the current mode.
- [x] Shows compass degrees and direction in both modes.
- [x] Shows encoder counts and calculated centimeters for both wheels in both modes.
- [x] Shows both joystick axes as percentages in joystick mode.
- [X] Show the latest ESP command in ESP mode, including speed changes. Row 2 of the LCD shows the last heading command (e.g. `deg:90`) on the left and the last move/speed command (e.g. `Move:10`, `Speed:50%`) or `failure` on the right.
- [X] Check the LCD on the car in both modes while driving and turning.
## Error handling and code quality

- [x] The Mega reports encoder stalls, turn timeouts, and compass read failures over Serial.
- [x] Show an error on the LCD for the chosen error-handling implementation and demonstrate it. The rubric requires one implementation.
- [x] Mark error-handling lines with the exact `// ERROR handling` comment requested by the guidelines.
- [x] The sketches organize driving, turning, LCD updates, and web request handling into functions.
- [ ] Finish code cleanup for Moodle. Remove unused variables and commented-out debug output, and correct stale comments that still refer to the old distance buttons.

## Presentation

- [ ] Be ready at the group's assigned presentation time. The checklist lists a 5-point penalty for arriving late.
