# Interactive Trojan Horse Exhibit

An interactive museum-style Trojan Horse that lights up, listens to a visitor,
and tells stories about USC history and traditions.

Built for **EE 105** using an **EE105 trainer board**, an **Elegoo UNO R3**, a
laptop, an external pushbutton, LEDs, voice recognition, text-to-speech, and a
two-level 3D-printed display stand.

![Physical Trojan Horse centerpiece](docs/images/horse.png)

## Final Demo

[![Watch the Interactive Trojan Horse demonstration](https://img.youtube.com/vi/VIDEO_ID/maxresdefault.jpg)](https://youtu.be/Y-S3-Umf1yY 
<img width="263" height="36" alt="image" src="https://github.com/user-attachments/assets/07d30ada-3e8d-491c-ba35-e8b803b98b62" />
)

> [Watch the 28-second project demo](docs/media/trojan-horse-demo.mp4)

## Design concept

The stand is designed as two arched electronics floors: the Elegoo UNO and
emblem-light circuit above, and the larger EE105 trainer board below.

| Original sketch | Two-level concept visualization |
|---|---|
| ![Original exhibit sketch](docs/images/concept-sketch.png) | ![Two-level exhibit concept](docs/images/concept-render.png) |

## What it does

1. A visitor presses the button on the exhibit base.
2. The Elegoo UNO lights the USC emblem and sends `START` to the laptop.
3. The laptop tells the EE105 board to enter its prompting/listening states.
4. The visitor says or types one of five topics:
   - USC
   - Trojan
   - Fight On
   - Cardinal & Gold
   - Fight Song
5. The horse tells the selected story through the laptop or an external speaker.
6. The EE105 board's RGB LED indicates the current state, then the system resets.

## System architecture

```mermaid
flowchart LR
    B[Visitor button] --> U[Elegoo UNO R3]
    U -->|USB serial: START| L[Laptop Python program]
    L -->|USB serial: state commands| E[EE105 trainer board]
    M[Laptop microphone] --> L
    L --> S[Speaker / text-to-speech]
    U --> G[USC emblem LEDs]
    E --> R[RGB state LED]
```

The UNO and EE105 board are **not electrically connected to each other**. Each
board has its own USB connection, and the Python program bridges them safely.

## Repository layout

```text
firmware/
  ee105_button_calibrator/   A1/S1 calibration sketch
  ee105_exhibit_controller/  EE105 state and RGB controller
  uno_external_button/       Visitor button and emblem LED controller
software/laptop/
  exhibit.py                 Two-board serial and interaction program
  stories.json               Editable prompts and story content
docs/
  SETUP.md                    Complete installation and test procedure
  WIRING.md                   Button, LED, USB, and safety wiring
  ARCHITECTURE.md             States and serial protocol
  CONTENT.md                  Editing stories and adding fight-song audio
  images/                     Real build photos and concept artwork
  media/                      Demo video
cad/
  README.md                   Where to add Fusion/STL/STEP exports
```

## Hardware

- EE105 trainer board with Arduino Nano 33 BLE Sense Rev2
- Elegoo/Arduino UNO R3
- Momentary two-terminal pushbutton
- Breadboard and jumper wires
- LED or USC emblem lighting
- 220 Ω current-limiting resistor for each directly driven LED
- Laptop with two usable USB data connections or a USB-C hub
- Optional USB/external speaker
- Trojan Horse and two-level 3D-printed stand

## Quick start

For the detailed procedure, read [docs/SETUP.md](docs/SETUP.md).

1. Upload `firmware/ee105_exhibit_controller/ee105_exhibit_controller.ino` to
   the Nano 33 BLE Sense Rev2.
2. Upload `firmware/uno_external_button/uno_external_button.ino` to the UNO R3.
3. Install the laptop dependency:

   ```bash
   cd software/laptop
   python3 -m pip install -r requirements.txt
   ```

4. Find both serial ports:

   ```bash
   python3 -m serial.tools.list_ports -v
   ```

5. Run the keyboard-input test, substituting the ports reported on your laptop:

   ```bash
   python3 exhibit.py \
     --port /dev/cu.usbmodem1401 \
     --button-port /dev/cu.usbmodem1201 \
     --mode keyboard
   ```

6. Press the external button and follow the prompt.

For microphone input, install `requirements-voice.txt` and use `--mode voice`.

## EE105 LED states

| State | RGB color |
|---|---|
| Idle | Off |
| Prompting | Yellow/gold |
| Listening | Blue |
| Playing | Green |
| Error/unrecognized response | Red |

## Safety

- The Nano 33 BLE Sense uses **3.3 V logic and is not 5 V tolerant**.
- Do not connect a 5 V UNO output directly to the EE105/Nano pins.
- Do not solder to course-owned hardware without instructor approval.
- Use a resistor for every directly driven LED.
- Use a transistor or MOSFET driver for multiple or high-current LEDs.
- Close Arduino Serial Monitor before running `exhibit.py`; only one program can
  hold a serial port at a time.

## Team

- Mingfei Chen
- Violet Wei
- Shambhavi Sharma
- Melissa Bertoli
- Sadiya Guracha

## Project status

The electronics, two-board serial bridge, keyboard interaction, voice mode, and
story system are implemented. Add the final Fusion/STL/STEP exports under
`cad/` when they are ready.

## License and notice

The original source code is available under the [MIT License](LICENSE).
See [NOTICE.md](NOTICE.md) for media, music, university-mark, and affiliation
information.
