# Wiring

## System-level connection

```text
External button ──> Elegoo UNO R3 ──USB──┐
                                          ├──> Laptop running exhibit.py
EE105 + Nano 33 BLE Sense Rev2 ──USB─────┘
```

There is no signal wire between the UNO and EE105 board. The laptop receives
`START` from the UNO and sends `TRIGGER` to the EE105 board over two separate
serial connections.

## External visitor button

The two-terminal button has no polarity.

| Button terminal | Connect to UNO |
|---|---|
| Terminal 1 | Digital pin D2 |
| Terminal 2 | Any GND pin |

The firmware configures D2 as `INPUT_PULLUP`:

- Released = HIGH
- Pressed = LOW

Do not connect the button to 5 V.

## Emblem LED prototype

```text
UNO D9 ── 220 Ω resistor ── LED anode (+)
UNO GND ─────────────────── LED cathode (-)
```

For a standard LED, the longer leg is normally the anode. If it does not light,
disconnect power and reverse the LED.

The resistor may be placed anywhere in series with the LED. Do not wrap bare
resistor leads directly around the LED legs for the final exhibit; use the
breadboard, soldered connections, or insulated connectors.

For multiple LEDs or an LED strip, use a transistor/MOSFET driver and an
appropriate external supply. Do not draw the full lighting current from D9.

## EE105 board

- Connect the Nano 33 BLE Sense Rev2 to the laptop using the Nano USB port.
- Set the trainer-board selector to **Module 1** when calibrating Network 1/A1.
- The built-in RGB LED provides EE105 state feedback.
- Keep 5 V UNO signals away from the Nano's 3.3 V pins.

## USB arrangement

A working layout is:

```text
Mac USB-C port → USB-C hub
                 ├── USB-A data cable → UNO R3
                 └── USB data cable   → EE105/Nano
```

If a board disappears when both are connected, verify that the hub and both
cables support data. A powered hub may help if additional USB devices or a USB
speaker are attached.
