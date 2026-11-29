# Architecture and Serial Protocol

## Responsibilities

### Elegoo UNO R3

- Debounces the external visitor button.
- Prints `START` once for each valid press.
- Lights the emblem preview LED for five seconds.

### EE105 board / Nano 33 BLE Sense Rev2

- Receives exhibit-state commands from the laptop.
- Displays prompting, listening, playing, and error colors.
- Reports `START`, `READY`, `RESET_ACK`, and status data.
- Retains S1 calibration support for diagnostics.

### Laptop

- Opens both USB serial ports.
- Bridges a UNO `START` into an EE105 `TRIGGER`.
- Speaks the introduction and selected story.
- Collects keyboard or microphone input.
- Classifies the visitor's topic phrase.
- Resets the interaction after playback.

## Interaction sequence

```mermaid
sequenceDiagram
    participant Visitor
    participant UNO
    participant Laptop
    participant EE105

    Visitor->>UNO: Press button
    UNO->>Laptop: START
    Laptop->>EE105: TRIGGER
    EE105->>Laptop: START
    Laptop->>EE105: PROMPTING
    Laptop-->>Visitor: Speak introduction
    Laptop->>EE105: LISTENING
    Visitor-->>Laptop: Topic phrase
    Laptop->>EE105: PLAYING
    Laptop-->>Visitor: Tell selected story
    Laptop->>EE105: RESET
    EE105->>Laptop: RESET_ACK
```

## Serial settings

Both boards use:

```text
115200 baud
8 data bits
no parity
1 stop bit
newline-terminated text commands
```

## UNO to laptop

| Message | Meaning |
|---|---|
| `BUTTON_READY` | UNO startup complete |
| `START` | Valid visitor-button press |

## EE105 to laptop

| Message | Meaning |
|---|---|
| `READY idle=... trigger_delta=... s1_trigger=...` | Calibration complete |
| `START` | Interaction started |
| `RESET_ACK` | Returned to idle |
| `STATUS idle=... current=... active=...` | Diagnostic values |

## Laptop to EE105

| Command | Effect |
|---|---|
| `TRIGGER` | Start interaction |
| `PROMPTING` | Yellow/gold RGB state |
| `LISTENING` | Blue RGB state |
| `PLAYING` | Green RGB state |
| `ERROR` | Red RGB state |
| `RESET` | Return to idle |
| `STATUS` | Request diagnostic line |
