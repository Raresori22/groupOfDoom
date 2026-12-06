# Final demonstration checklist


## General guidelines

- [ ] **Build quality.** The car has no loose or hanging parts and does not fall over easily.
- [ ] **Wiring quality.** Wires are neat, have very little excess length, and do not stick up chaotically.
- [x] **Motor calibration.** Drive 50 cm straight with at most 5 cm of sideways drift. The 50 cm run was reported straight and on distance.
- [x] **Encoder control.** The car drives 10 cm and 50 cm forward and backward using encoder feedback.
- [x] **Mode switching.** A button switches between Joystick and ESP control.

## Compass

- [x] **Calibration and accuracy.** The sketch records the initial compass reading, calculates the offset at startup, and applies it to future readings. Start or reset the car facing true North and check readings near 0°/360° for North, 90° for East, 180° for South, and 270° for West.

## Joystick control

- [x] **Drive.** Changing the stick position changes driving direction and speed.

## Webpage control

- [x] **Distance control.** The car drives the selected 10 cm or 50 cm forward or backward.
- [x] **Compass-based turning.** Webpage turns finish within ±5° of the requested angle in both clockwise and counterclockwise directions. Recheck after the car settles because occasional overshoot of about 6° was reported.
- [x] **Find buttons.** Find North, South, West, and East each rotate the car to face the selected direction.
- [x] **Set Speed text box.** Valid driving speeds are sent to the car over UART. Out-of-range input is rejected before sending and shows a warning next to the text box.

## LCD display

- [X] **Mode.** Shows the current mode, ESP or Joystick. Recheck the Joystick label on the 20-column screen.
- [x] **Compass.** Shows the current angle and compass direction in both modes. Recheck that the Joystick layout leaves the live heading visible.
- [x] **Encoder.** Shows each wheel's pulse count and distance in centimeters in both modes. Recheck that the Joystick text fits without spilling into the encoder rows.
- [X] **Joystick values.** Shows both analog axis values only in Joystick mode. The sketch represents them as percentages. Recheck that both values fit on the screen.
- [x] **ESP commands.** Shows the latest ESP command only in ESP mode. The display handles commands such as `Move:10`, `Turn:20`, `Speed:50%`, and `Find:North`.

## Error handling

- [x] **One error-handling implementation with an LCD error.** The chosen example is a stuck ESP turn. Show that the car tries harder, tries the other way, then stops and displays `failure`. The current stages start at 5, 10, and 15 seconds if the target stays out of reach. The last reported hardware test did not show reversal or the LCD error.
- [x] **Code comments (page 5).** Mark the stuck-turn error-handling code with `// ERROR handling`.

## Code quality and Moodle submission (page 6)

- [x] Divide driving, turning, LCD updates, and ESP request handling into separate functions.
- [ ] Remove unnecessary code, use clear names, and comment the key sections before submitting the demo code to Moodle.
- [ ] Be ready to explain how the code works during the demo.

## Presentation

Arrive at the group's assigned presentation time. The official checklist applies a **5-point penalty** for arriving late.

## Pre-demo car tests

Tick each test after running it on the car with the firmware you plan to demonstrate. Use the same batteries and surface as the demo when possible. For distance tests, mark the starting point and straight reference line, then measure from the same point on the chassis after it stops. For wheel-only tests, put the car on a stable stand with the drive wheels clear.

### Startup and setup

- [ ] Inspect the battery, boards, wheels, and cables. Nothing is loose, dragging, or rubbing a wheel.
- [x] Power up with the car facing true North. The LCD shows ESP mode, a heading near 0°/360° N, and the wheels stay still.
- [X] Connect to the demo Wi-Fi and load the ESP page on the device you will use. Check that the buttons, speed field, and turn slider all load.
- [x] Reboot both boards and reconnect. Verify the page works again and the wheels stay still until commanded.

### Joystick and mode switching

- [X] In Joystick mode, let go of the stick. Both wheels remain still.
- [X] Test forward, reverse, left, and right. Compare small and large stick movements. The car responds in the intended direction and speeds up as the stick moves farther.
- [X] Press the mode button several times, including one long press. Each press changes mode once and the LCD label follows.
- [X] In Joystick mode, send a webpage move and a turn. Neither takes control of the motors.
- [X] On the stand, hold the joystick forward and press the mode button. Both wheels should stop when ESP mode takes over. Record a failure if they keep spinning.
- [X] On the stand, press the mode button during an ESP move and again during a separate compass turn. Record when the motors stop and when the LCD changes mode. This probes whether the car can hand over control during a maneuver.

### ESP distances and speed

- [X] **Forwards 10 cm** travels about 10 cm forward and stops.
- [X] **Backwards 10 cm** travels about 10 cm backward and stops.
- [X] **Forwards 50 cm** travels about 50 cm forward and stops within 5 cm of the straight reference line.
- [X] **Backwards 50 cm** travels about 50 cm backward and stops. Record any sideways drift.
- [X] Repeat the 50 cm forward run three times at the same speed. Record the distance and sideways drift for each run.
- [X] Compare the same 50 cm command at two valid speeds, such as 30% and 60%. The car changes speed and still stops near the requested distance.
- [X] Try the valid boundary values `1` and `100` on the stand. Each is accepted and displayed correctly.
- [X] Try blank input, `abc`, `12.5`, `0`, and `101`. Each shows a warning, and the last valid setting stays in effect.
- [X] Send a second move while the first is running, on the stand. Record whether it is queued, ignored, or executed. Check for any unexpected extra movement after both commands settle. (IT'S QUEUED)

### Compass and turning

- [X] Check Find North, East, South, and West from different starting headings. Read the heading after the car settles.
- [X] Test a clockwise and a counterclockwise slider command, such as +30° and −30°. The car initially turns in the requested direction and finishes within ±5° of its target.
- [X] Test small turns in both directions and repeat a larger turn from each side. Check for overshoot, repeated corrections, or a timeout.
- [X] Cross North in both directions. From about 350°, request +20° and expect about 10°. From about 10°, request −20° and expect about 350°.
- [X] Try large slider commands, such as +270° and −270°. Record whether the car takes the requested direction or the shorter path to the same heading.
- [X] Select the direction the car already faces. The car should stay still if it is already within the heading tolerance.
- [X] Use **Set Current Direction as North** with the car facing a different direction. The LCD shows 0° N. After Find East, Find North returns to the newly set reference.

### LCD in both modes

- [X] Joystick mode shows its label and both X/Y percentages. Move from 100% back to a shorter value and check for leftover digits.
- [X] ESP mode shows its label and the latest move, speed, slider turn, or Find command. Switch both ways and check that the previous mode's text disappears.
- [X] The live compass angle and direction are readable in both modes.
- [X] Both modes show separate L and R pulse counts and calculated centimeters. Drive a short distance and check that both wheel readings update and both rows stay readable.

### Error recovery and return to normal

- [X] On the stand, keep the chassis heading fixed and send a Find command far from the current heading. Watch the wheels speed up around 5 seconds and reverse around 10 seconds. Around 15 seconds, both motors stop and the LCD shows `failure`.
- [X] After a failed turn, send a new turn and verify the old `failure` clears. Return the car to the floor and verify an ordinary turn can finish.
- [X] After a failed turn, switch to Joystick mode and verify the stick can drive the car normally.
- [X] Where the car can be tested safely, simulate loss of encoder feedback with power off before disconnecting the encoder. On the stand, issue a short move and verify the motors stop when the stall is detected. Power off again before reconnecting, then verify a normal move.
