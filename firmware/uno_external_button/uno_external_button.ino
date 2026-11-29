// Trojan Horse visitor button controller
// Board: Elegoo/Arduino UNO R3

const int BUTTON_PIN = 2;
const int EMBLEM_LED_PIN = 9;
const unsigned long DEBOUNCE_MS = 35;
const unsigned long EMBLEM_PREVIEW_MS = 5000;

bool stableState = HIGH;
bool lastReading = HIGH;
unsigned long lastChangedAt = 0;
unsigned long emblemStartedAt = 0;
bool emblemPreviewActive = false;

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(EMBLEM_LED_PIN, OUTPUT);
  digitalWrite(EMBLEM_LED_PIN, LOW);
  Serial.begin(115200);
  Serial.println("BUTTON_READY");
}

void loop() {
  bool reading = digitalRead(BUTTON_PIN);
  unsigned long now = millis();

  if (reading != lastReading) {
    lastReading = reading;
    lastChangedAt = now;
  }

  if (now - lastChangedAt >= DEBOUNCE_MS && reading != stableState) {
    stableState = reading;
    if (stableState == LOW) {
      Serial.println("START");
      digitalWrite(EMBLEM_LED_PIN, HIGH);
      emblemStartedAt = now;
      emblemPreviewActive = true;
    }
  }

  if (emblemPreviewActive && now - emblemStartedAt >= EMBLEM_PREVIEW_MS) {
    digitalWrite(EMBLEM_LED_PIN, LOW);
    emblemPreviewActive = false;
  }
}
