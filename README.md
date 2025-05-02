# Wearable Mouse
## Contributors
- Samantha Ballesteros (2025)
- Shatayu Mehta (2025)
## Files
### WearableMouseController.ino
This is the sketch uploaded to the wearable mouse's microcontroller unit (MCU), only compatible with the Arduino Nano 33 BLE Sense Rev2. It takes in readings from various sensors (two hall effect sensors, a push button, and the embedded IMUs), processes the data, and sends the appropriate message to a BLE connection. These messages are either "RIGHT", "LEFT", "CLICK", or "SWIPE". \

"RIGHT" is sent if a clockwise rotation is detected by the hall effect sensors. \
"LEFT" is sent if a counter-clockwise rotation is detected by the hall effect sensors. \
"CLICK" is sent once the push button is released.A stabilization algorithm is applied to counteract oscillating readings in the transition to and from being pressed and not pressed. \
"SWIPE" is sent if the total acceleration detected by the IMUs exceeds a certain threshold.
### wearable_mouse_receiver.py
This python script creates a connection to the arduino and receives the messages sent. It then executes certain actions based on the message. Receiving specific messages results in the following actions: \

"RIGHT": The page is scrolled down 3 lines. \
"LEFT": The page is scrolled up 3 lines. \
"CLICK": Either a single or double click is executed if consecutive click messages are recieved within a specific window. \
"SWIPE": A tab is sent to the keyboard, moving the selected item.
