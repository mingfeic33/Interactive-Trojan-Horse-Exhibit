// EE105 Trojan Horse exhibit controller
// Target: Arduino Nano 33 BLE Sense Rev2 mounted on the EE105 trainer board.
//
// The sketch treats a large change at A1 (Network 1) as the activation press.
// Calibrate BUTTON_ACTIVE_DELTA with ee105_button_calibrator.ino first.

const int BUTTON_NETWORK_PIN = A1;

// The reassembled board's S1 pulse overlaps its idle noise too closely for a
// museum-safe trigger. The visitor button on the UNO sends the serial TRIGGER
// command instead. Set this true only for supervised S1 diagnostics.
const bool ENABLE_S1_TRIGGER = false;

// Change this after calibration. It should be comfortably below the smallest
// observed |pressed reading - idle reading|, but above normal idle noise.
// Current measurements after reassembly:
// idle average ~329, idle maximum ~344, S1 pulse maximum ~350-371.
// S1 is an upward pulse. Requiring two consecutive high samples rejects a
// single noisy ADC sample while keeping the threshold low enough to see S1.
const int BUTTON_ACTIVE_DELTA = 18;
const int BUTTON_RELEASE_DELTA = 10;
const int BUTTON_REQUIRED_SAMPLES = 2;

const unsigned long IDLE_CALIBRATION_MS = 3000;
const unsigned long BUTTON_ARM_DELAY_MS = 1000;
const unsigned long RELEASE_STABLE_MS = 120;

enum ExhibitState {
  STATE_IDLE,
  STATE_PROMPTING,
  STATE_LISTENING,
  STATE_PLAYING,
  STATE_ERROR
};

ExhibitState exhibitState = STATE_IDLE;
int idleReading = 0;
bool sessionActive = false;
bool buttonLatched = false;
unsigned long releasedSince = 0;
unsigned long buttonEnableAt = 0;
int consecutiveActiveSamples = 0;
String commandBuffer;

// The Nano 33 BLE Sense RGB LED is active-low.
void setRgb(bool red, bool green, bool blue) {
  digitalWrite(LEDR, red ? LOW : HIGH);
  digitalWrite(LEDG, green ? LOW : HIGH);
  digitalWrite(LEDB, blue ? LOW : HIGH);
}

void applyStateLighting() {
  switch (exhibitState) {
    case STATE_IDLE:
      setRgb(false, false, false);
      break;
    case STATE_PROMPTING:
      setRgb(true, true, false);   // Yellow/gold
      break;
    case STATE_LISTENING:
      setRgb(false, false, true);  // Blue
      break;
    case STATE_PLAYING:
      setRgb(false, true, false);  // Green
      break;
    case STATE_ERROR:
      setRgb(true, false, false);  // Red
      break;
  }
}

void setState(ExhibitState newState) {
  exhibitState = newState;
  applyStateLighting();
}

void startExperience() {
  if (sessionActive) {
    return;
  }

  sessionActive = true;
  setState(STATE_PROMPTING);
  Serial.println("START");
}

void resetExperience() {
  sessionActive = false;
  consecutiveActiveSamples = 0;
  setState(STATE_IDLE);
  Serial.println("RESET_ACK");
}

void handleCommand(String command) {
  command.trim();
  command.toUpperCase();

  if (command == "PROMPTING") {
    setState(STATE_PROMPTING);
  } else if (command == "LISTENING") {
    setState(STATE_LISTENING);
  } else if (command == "PLAYING") {
    setState(STATE_PLAYING);
  } else if (command == "ERROR") {
    setState(STATE_ERROR);
  } else if (command == "RESET") {
    resetExperience();
  } else if (command == "TRIGGER") {
    // Allows laptop-only testing before the physical button is ready.
    startExperience();
  } else if (command == "STATUS") {
    Serial.print("STATUS idle=");
    Serial.print(idleReading);
    Serial.print(" current=");
    Serial.print(analogRead(BUTTON_NETWORK_PIN));
    Serial.print(" active=");
    Serial.println(sessionActive ? "1" : "0");
  }
}

void readSerialCommands() {
  while (Serial.available() > 0) {
    char incoming = Serial.read();
    if (incoming == '\n' || incoming == '\r') {
      if (commandBuffer.length() > 0) {
        handleCommand(commandBuffer);
        commandBuffer = "";
      }
    } else if (commandBuffer.length() < 80) {
      commandBuffer += incoming;
    }
  }
}

int calibrateIdleReading() {
  unsigned long started = millis();
  long total = 0;
  int samples = 0;

  while (millis() - started < IDLE_CALIBRATION_MS) {
    total += analogRead(BUTTON_NETWORK_PIN);
    samples++;
    delay(5);
  }

  return samples > 0 ? total / samples : analogRead(BUTTON_NETWORK_PIN);
}

void updateButton() {
  if (!ENABLE_S1_TRIGGER) {
    return;
  }

  int reading = analogRead(BUTTON_NETWORK_PIN);
  int upwardDelta = reading - idleReading;
  unsigned long now = millis();

  if (now < buttonEnableAt) {
    consecutiveActiveSamples = 0;
    return;
  }

  bool active = upwardDelta >= BUTTON_ACTIVE_DELTA;
  bool released = upwardDelta <= BUTTON_RELEASE_DELTA;

  if (active) {
    consecutiveActiveSamples++;
    if (!buttonLatched && consecutiveActiveSamples >= BUTTON_REQUIRED_SAMPLES) {
      buttonLatched = true;
      releasedSince = 0;
      startExperience();
    }
  } else {
    consecutiveActiveSamples = 0;
  }

  if (released && buttonLatched) {
    if (releasedSince == 0) {
      releasedSince = now;
    }
    if (now - releasedSince >= RELEASE_STABLE_MS) {
      buttonLatched = false;
      releasedSince = 0;
    }
  }
}

void setup() {
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);
  setRgb(false, false, false);

  analogReadResolution(12);
  Serial.begin(115200);
  while (!Serial && millis() < 5000) {
    // Wait briefly for USB serial.
  }

  Serial.println("CALIBRATING_IDLE_DO_NOT_PRESS");
  idleReading = calibrateIdleReading();
  buttonEnableAt = millis() + BUTTON_ARM_DELAY_MS;
  Serial.print("READY idle=");
  Serial.print(idleReading);
  Serial.print(" trigger_delta=");
  Serial.print(BUTTON_ACTIVE_DELTA);
  Serial.print(" s1_trigger=");
  Serial.println(ENABLE_S1_TRIGGER ? "enabled" : "disabled");
}

void loop() {
  readSerialCommands();
  updateButton();
  // S1 produces a very short pulse, so sample quickly enough not to miss it.
  delay(1);
}
