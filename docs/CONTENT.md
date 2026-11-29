# Editing Exhibit Content

All visitor-facing text is stored in
`software/laptop/stories.json`. Arduino firmware does not need to be re-uploaded
when wording changes.

## Available keys

```json
{
  "introduction": "Opening prompt",
  "retry": "Prompt after an unrecognized answer",
  "fallback": "Message before the default story",
  "closing": "Closing line",
  "stories": {
    "usc": {
      "title": "Story introduction",
      "body": "Story text"
    }
  }
}
```

The recognized story keys are:

- `usc`
- `trojan`
- `fight_on`
- `cardinal_gold`
- `fight_song`

To add a new topic, update both `classify_response()` in `exhibit.py` and the
`stories` object in `stories.json`.

## Optional fight-song recording

The `fight_song` entry references `fight_song.m4a`. That recording is not
included in this repository. Place a properly licensed recording at:

```text
software/laptop/fight_song.m4a
```

If the file is absent, the program uses the spoken `body` text instead.

## Validate JSON

After editing:

```bash
python3 -m json.tool software/laptop/stories.json > /dev/null
```
