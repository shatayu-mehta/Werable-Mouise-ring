import asyncio
import time
import sys
from bleak import BleakScanner, BleakClient # BLE library
from pynput import mouse as M       # For click and scroll
from pynput.mouse import Button
from pynput import keyboard as K    # For gesture swipe
from pynput.keyboard import Key

# Configure bluetooth connection variables (corresponding to those set in controller)
DEVICE_NAME = "Nano33BLEMouseControl"
SERVICE_UUID = "19B10000-E8F2-537E-4F6C-D104768A1214"
CHARACTERISTIC_UUID = "19B10001-E8F2-537E-4F6C-D104768A1214"

# Constants
SCROLL_LINES = 3                # lines per scroll
DOUBLE_CLICK_THRESHOLD = 450    # threshold for double-click (ms)

# Click variables
mouse = M.Controller()
click_count = 0
first_click_time = 0.0
last_message_time = time.monotonic()

# Gesture variables
keyboard = K.Controller()

# Called when bluetoooth data is received
def notification_handler(sender, data):
    global click_count, first_click_time, last_message_time
    
    # Remove whitespace
    command = data.decode('utf-8', errors='ignore').strip()
    cur_time = time.monotonic()

    # Update time
    last_message_time = cur_time
    print(f"DEBUG: {command}")

    # Execute action based on message from the arduino (reset click count unless in click)
    # If the ring is turned clockwise (RIGHT), scroll down
    if command == "RIGHT":
        mouse.scroll(0, -SCROLL_LINES)
        click_count = 0

    # If the ring is turned counter clockwise (LEFT), scroll up
    elif command == "LEFT":
        mouse.scroll(0, SCROLL_LINES)
        click_count = 0

    # If the push button is clicked, determine if it is a single or double click
    elif command == "CLICK":
        click_count += 1

        # Record the time if it's the first click (timeout for single click is handled in run)
        if click_count == 1:
            first_click_time = cur_time

        # If it is the second click, check if the clicks happened close enough to be a double click
        elif click_count == 2:
            # If two clicks within the double click window, execute double click
            if (cur_time - first_click_time) * 1000 <= DOUBLE_CLICK_THRESHOLD:
                mouse.click(Button.left, 2)
                click_count = 0
            else:
                # Timeout should handle click for the first 1, TODO: choose what option
                # Option 1: treat this click as the potential 1st click in a double click
                first_click_time = cur_time
                click_count = 1

                # Option 2: just click
                # mouse.click(Button.left, 1)
                # click_count = 0

    # If a swipe gesture is detected, move to next selection (tab)
    elif command == "SWIPE":
        keyboard.press(Key.tab)
        keyboard.release(Key.tab)
        


# The run loop executed by asyncio's run()
async def run():
    global click_count, first_click_time, last_message_time

    # Try to find the arduino in devices
    device = None
    devices = await BleakScanner.discover()
    for d in devices:
        if d.name == DEVICE_NAME:
            device = d
            break

    # Stop if the arduino was not found
    if not device:
        print(f"Device '{DEVICE_NAME}' not found!")
        return

    print(f"Found device: {device.address}")
    print("Connecting...")

    # Use BleakClient to connect to arduino with BLE
    async with BleakClient(device.address) as client:
        if client.is_connected:
            await asyncio.sleep(1.0) # Give arduino time to establish connection
            print("Connected!")
            print(f"Subscribing to notifications on {CHARACTERISTIC_UUID}...")
            try:
                # Begin receiving messages from the arduino
                await client.start_notify(CHARACTERISTIC_UUID, notification_handler)
                print("Notifications started. Ready for input.")

                # Run the script until the client is no longer connected
                while client.is_connected:
                    cur_time = time.monotonic()

                    # Clean up for single click (execute the click if it didn't belong to a double click)
                    if click_count == 1 and (cur_time - first_click_time) * 1000 > DOUBLE_CLICK_THRESHOLD:
                         # Single click if sequence wasn't interrupted by another message (delay to ignore original click message)
                         if (cur_time - last_message_time) * 1000 > 10:
                            mouse.click(Button.left, 1)
                            click_count = 0

                    await asyncio.sleep(0.05) # sleep for 50ms

            except Exception as e:
                print(f"Error: {e}")

            # Clean up
            finally:
                if client.is_connected:
                    print("Stopping notifications...")
                    try:
                        await client.stop_notify(CHARACTERISTIC_UUID)
                    except Exception as e:
                        print(f"Error stopping notifications: {e}")
                print("Disconnected.")
        else:
            print("Failed to connect.")

if __name__ == "__main__":
    try:
        asyncio.run(run())
    except KeyboardInterrupt:
        print("\nScript interrupted by user. Exiting.")
        sys.exit(0)
    except Exception as e:
         print(f"Error: {e}")