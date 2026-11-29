#!/usr/bin/env python3
"""Laptop controller for the EE105 Trojan Horse exhibit.

The EE105 board sends START over USB serial. This program prompts the visitor,
collects a keyboard or spoken response, tells the selected story, and resets
the board. On macOS, speech output uses the built-in `say` command.
"""

from __future__ import annotations

import argparse
from contextlib import nullcontext
import json
import platform
import re
import select
import shutil
import subprocess
import sys
import time
from pathlib import Path

try:
    import serial
    from serial.tools import list_ports
except ImportError as exc:
    raise SystemExit(
        "Missing pyserial. Run: python3 -m pip install -r requirements.txt"
    ) from exc


HERE = Path(__file__).resolve().parent


def load_content(path: Path) -> dict:
    with path.open("r", encoding="utf-8") as handle:
        return json.load(handle)


def find_serial_port(requested: str | None) -> str:
    if requested:
        return requested

    ports = list(list_ports.comports())
    likely = []
    for port in ports:
        text = f"{port.device} {port.description} {port.manufacturer or ''}".lower()
        if any(token in text for token in ("arduino", "nano", "usbmodem")):
            likely.append(port.device)

    if len(likely) == 1:
        return likely[0]
    if len(likely) > 1:
        print("Multiple likely boards found:")
        for index, device in enumerate(likely, start=1):
            print(f"  {index}. {device}")
        choice = int(input("Select port number: ")) - 1
        return likely[choice]

    if not ports:
        raise SystemExit("No serial devices found. Connect the EE105 board over USB.")

    print("Available serial ports:")
    for index, port in enumerate(ports, start=1):
        print(f"  {index}. {port.device} — {port.description}")
    choice = int(input("Select port number: ")) - 1
    return ports[choice].device


class ExhibitVoice:
    def __init__(self, rate: int = 175) -> None:
        self.rate = rate

    def speak(self, text: str) -> None:
        print(f"HORSE: {text}")
        system = platform.system()
        if system == "Darwin" and shutil.which("say"):
            subprocess.run(["say", "-r", str(self.rate), text], check=False)
        elif shutil.which("espeak"):
            subprocess.run(["espeak", text], check=False)
        else:
            # Text remains visible if no text-to-speech program is available.
            print("[No system text-to-speech program detected]")

    def play_audio(self, path: Path) -> bool:
        if not path.exists():
            print(f"[Sung audio not found: {path.name}; using spoken fallback]")
            return False

        print(f"HORSE AUDIO: {path.name}")
        if platform.system() == "Darwin" and shutil.which("afplay"):
            subprocess.run(["afplay", str(path)], check=False)
            return True
        if shutil.which("ffplay"):
            subprocess.run(
                ["ffplay", "-nodisp", "-autoexit", str(path)],
                check=False,
            )
            return True

        print("[No audio player detected; using spoken fallback]")
        return False


class VisitorInput:
    def __init__(self, mode: str) -> None:
        self.mode = mode

    def get_response(self) -> str:
        if self.mode == "keyboard":
            return input(
                "VISITOR (USC, Trojan, Fight On, Cardinal & Gold, or Fight Song): "
            ).strip()

        try:
            import speech_recognition as sr
            import sounddevice as sd
        except ImportError:
            print("Voice package missing; falling back to keyboard.")
            return input(
                "VISITOR (USC, Trojan, Fight On, Cardinal & Gold, or Fight Song): "
            ).strip()

        recognizer = sr.Recognizer()
        try:
            sample_rate = 16000
            seconds = 7
            print(f"Listening for {seconds} seconds—speak now...")
            recording = sd.rec(
                int(seconds * sample_rate),
                samplerate=sample_rate,
                channels=1,
                dtype="int16",
            )
            sd.wait()
            audio = sr.AudioData(recording.tobytes(), sample_rate, 2)
            print("Interpreting your response...")
            result = recognizer.recognize_google(audio)
            print(f"VISITOR: {result}")
            return result
        except Exception as exc:  # Keep exhibit usable if microphone/network fails.
            print(f"Voice recognition failed ({exc}); falling back to keyboard.")
            return input(
                "VISITOR (USC, Trojan, Fight On, Cardinal & Gold, or Fight Song): "
            ).strip()


def classify_response(response: str) -> str | None:
    normalized = re.sub(r"[^a-z0-9 ]", " ", response.lower())
    normalized = re.sub(r"\s+", " ", normalized).strip()

    # Check the most specific overlapping phrases first.
    if "fight song" in normalized or normalized == "song":
        return "fight_song"
    if "cardinal and gold" in normalized or "cardinal gold" in normalized:
        return "cardinal_gold"
    if "school colors" in normalized or "school colours" in normalized:
        return "cardinal_gold"
    if "fight on" in normalized or "victory sign" in normalized:
        return "fight_on"
    if (
        "usc" in normalized
        or "u s c" in normalized
        or "southern california" in normalized
    ):
        return "usc"
    if "trojan" in normalized or "grant imahara" in normalized:
        return "trojan"
    return None


def send(board: serial.Serial, command: str) -> None:
    board.write((command + "\n").encode("utf-8"))
    board.flush()
    print(f"→ BOARD: {command}")


def run_interaction(
    board: serial.Serial,
    content: dict,
    voice: ExhibitVoice,
    visitor: VisitorInput,
) -> None:
    send(board, "PROMPTING")
    voice.speak(content["introduction"])

    selected = None
    for attempt in range(2):
        send(board, "LISTENING")
        response = visitor.get_response()
        selected = classify_response(response)
        if selected:
            break
        send(board, "ERROR")
        voice.speak(content["retry"])

    if not selected:
        selected = "usc"
        voice.speak(content["fallback"])

    send(board, "PLAYING")
    story = content["stories"][selected]
    voice.speak(story["title"])
    audio_name = story.get("audio_file")
    audio_played = bool(audio_name) and voice.play_audio(HERE / audio_name)
    if not audio_played:
        voice.speak(story["body"])
    voice.speak(content["closing"])
    send(board, "RESET")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="Serial port, e.g. /dev/cu.usbmodem101")
    parser.add_argument(
        "--button-port",
        help="Optional UNO visitor-button serial port, e.g. /dev/cu.usbmodem1101",
    )
    parser.add_argument(
        "--mode",
        choices=("keyboard", "voice"),
        default="keyboard",
        help="Visitor input method. Start with keyboard for reliable testing.",
    )
    parser.add_argument(
        "--content",
        type=Path,
        default=HERE / "stories.json",
        help="Path to story content JSON.",
    )
    parser.add_argument("--rate", type=int, default=175, help="Speech rate on macOS.")
    args = parser.parse_args()

    content = load_content(args.content)
    port = find_serial_port(args.port)
    print(f"Connecting to EE105 board on {port}...")

    button_context = (
        serial.Serial(args.button_port, 115200, timeout=0.02)
        if args.button_port
        else nullcontext(None)
    )

    with serial.Serial(port, 115200, timeout=0.20) as board, button_context as button:
        # Opening a serial port may reset the Nano. Give it time to calibrate.
        time.sleep(3.0)
        board.reset_input_buffer()
        if button:
            button.reset_input_buffer()
        voice = ExhibitVoice(rate=args.rate)
        visitor = VisitorInput(mode=args.mode)

        print("Exhibit controller running.")
        if button:
            print(f"UNO visitor button connected on {args.button_port}.")
            print("Press the breadboard button, press S1, or type TRIGGER.")
        else:
            print("Press S1, or type TRIGGER here and press Return.")

        try:
            while True:
                raw = board.readline()
                if raw:
                    line = raw.decode("utf-8", errors="replace").strip()
                    if line:
                        print(f"← BOARD: {line}")
                        if line == "START":
                            run_interaction(board, content, voice, visitor)
                            if button:
                                button.reset_input_buffer()

                if button:
                    button_raw = button.readline()
                    if button_raw:
                        button_line = button_raw.decode(
                            "utf-8", errors="replace"
                        ).strip()
                        if button_line:
                            print(f"← BUTTON: {button_line}")
                            if button_line == "START":
                                send(board, "TRIGGER")

                # Allow software testing without opening Serial Monitor, since
                # only one program can hold the board's serial port at a time.
                readable, _, _ = select.select([sys.stdin], [], [], 0)
                if readable:
                    terminal_command = sys.stdin.readline().strip().upper()
                    if terminal_command in ("T", "TRIGGER"):
                        send(board, "TRIGGER")
                    elif terminal_command == "STATUS":
                        send(board, "STATUS")
                    elif terminal_command:
                        print("Type TRIGGER to start, STATUS to inspect, or Ctrl+C to stop.")
        except KeyboardInterrupt:
            print("\nStopping exhibit controller.")
            send(board, "RESET")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
