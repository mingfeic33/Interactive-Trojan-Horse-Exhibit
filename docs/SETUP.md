# Setup and Testing

## 1. Prepare the Arduino IDE

Install Arduino IDE 2.x. In Boards Manager, install **Arduino Mbed OS Nano
Boards**.

The two targets are:

| Controller | Arduino IDE selection |
|---|---|
| EE105 board | Arduino Nano 33 BLE Sense Rev2 |
| Button board | Arduino UNO |

## 2. Upload the UNO visitor-button firmware

1. Connect only the UNO if the ports are hard to distinguish.
2. Select **Arduino UNO** and its current port.
3. Open and upload
   `firmware/uno_external_button/uno_external_button.ino`.
4. Open Serial Monitor at `115200` baud.
5. Confirm it prints `BUTTON_READY`.
6. Press the breadboard button and confirm it prints `START` once per press.
7. Close Serial Monitor.

## 3. Upload the EE105 firmware

1. Connect the Nano's USB port on the EE105 board.
2. Select **Arduino Nano 33 BLE Sense Rev2** and its current port.
3. Open and upload
   `firmware/ee105_exhibit_controller/ee105_exhibit_controller.ino`.
4. Do not press S1 during the first three seconds after reset.
5. Open Serial Monitor at `115200` baud and confirm output similar to:

   ```text
   CALIBRATING_IDLE_DO_NOT_PRESS
   READY idle=329 trigger_delta=18 s1_trigger=disabled
   ```

6. Close Serial Monitor.

The production controller intentionally leaves `ENABLE_S1_TRIGGER` set to
`false`. The measured S1 pulse on the reassembled board overlapped normal ADC
noise, so the reliable visitor trigger is the UNO button.

## 4. Optional EE105 S1 calibration

Use `firmware/ee105_button_calibrator/ee105_button_calibrator.ino` only when
diagnosing S1 or a different EE105 board.

1. Set the EE105 selector to **Module 1**.
2. Upload the calibrator.
3. Open Serial Monitor at `115200`.
4. Record several idle `min`, `max`, and `average` lines.
5. Press S1 repeatedly and compare the maximum values.
6. Set thresholds only if the press pulse is reliably outside idle noise.
7. Restore `ee105_exhibit_controller.ino` afterward.

## 5. Prepare Python

Python 3.10 or newer is recommended.

```bash
cd software/laptop
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install --upgrade pip
python3 -m pip install -r requirements.txt
```

For microphone input:

```bash
python3 -m pip install -r requirements-voice.txt
```

Voice recognition uses the laptop microphone and Google's speech recognizer,
so it requires microphone permission and an internet connection. If it fails,
the program falls back to keyboard input.

## 6. Identify both USB serial ports

Connect both boards through data-capable cables and a suitable hub if needed.

```bash
python3 -m serial.tools.list_ports -v
```

Typical macOS output includes two entries such as:

```text
/dev/cu.usbmodem1201  Arduino UNO
/dev/cu.usbmodem1401  Nano 33 BLE
```

Port numbers may change after reconnecting the hub.

## 7. Run the complete exhibit

Start with keyboard mode:

```bash
python3 exhibit.py \
  --port /dev/cu.usbmodem1401 \
  --button-port /dev/cu.usbmodem1201 \
  --mode keyboard
```

Then test voice mode:

```bash
python3 exhibit.py \
  --port /dev/cu.usbmodem1401 \
  --button-port /dev/cu.usbmodem1201 \
  --mode voice
```

You should see:

```text
← BUTTON: START
→ BOARD: TRIGGER
← BOARD: START
→ BOARD: PROMPTING
→ BOARD: LISTENING
→ BOARD: PLAYING
→ BOARD: RESET
← BOARD: RESET_ACK
```

## 8. Software-only test

With the Python program running, type `TRIGGER` and press Return. This starts an
interaction without pressing the physical button. Type `STATUS` to request an
EE105 status line.

## Troubleshooting

### Only Bluetooth ports appear

- Confirm both USB cables support data, not charging only.
- Try a different hub port.
- Connect one board at a time to identify it.
- Press the Nano reset button once and list ports again.

### `Device not configured`

The board disconnected, reset, or changed port names. Stop the program, run the
port-list command again, and restart with the new port.

### The button prints `START`, but the exhibit does nothing

- Confirm `--button-port` is the UNO and `--port` is the EE105 Nano.
- Close every Arduino Serial Monitor window.
- Confirm the EE105 board printed `READY` before starting Python.

### The button triggers repeatedly

Check that it is wired between D2 and GND. The sketch uses `INPUT_PULLUP`, so an
external pull-up resistor is not required.

### No spoken audio

On macOS, confirm the intended speaker is selected under System Settings →
Sound. The program uses `say` for stories and `afplay` for optional audio files.
