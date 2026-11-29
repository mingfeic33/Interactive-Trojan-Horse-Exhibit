# Contributing

1. Create a branch for each hardware, software, content, or CAD change.
2. Keep visitor-facing wording in `software/laptop/stories.json`.
3. Do not commit API keys, personal credentials, virtual environments, or
   unlicensed audio.
4. Test JSON and Python before opening a pull request:

   ```bash
   python3 -m json.tool software/laptop/stories.json > /dev/null
   python3 -m py_compile software/laptop/exhibit.py
   ```

5. For firmware changes, record the selected Arduino board and confirm the
   serial messages at `115200` baud.
6. Update wiring or setup documentation whenever a pin, command, or dependency
   changes.
