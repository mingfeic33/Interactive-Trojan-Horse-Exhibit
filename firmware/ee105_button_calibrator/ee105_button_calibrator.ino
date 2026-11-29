// EE105 Trojan Horse - Network 1 button calibrator
// Set the EE105 module selector to Module 1 before running this sketch.

const int BUTTON_NETWORK_PIN = A1;

void setup() {
  analogReadResolution(12);  // Readings range from 0 to 4095.
  Serial.begin(115200);
  while (!Serial && millis() < 5000) {
    // Wait briefly for the laptop serial connection.
  }

  Serial.println("EE105 A1 CALIBRATOR");
  Serial.println("Set selector to Module 1.");
  Serial.println("Leave S1 untouched for five lines, then press it during five lines.");
  Serial.println("Each line reports one second of fast samples.");
}

void loop() {
  unsigned long started = millis();
  long total = 0;
  int samples = 0;
  int minimum = 4095;
  int maximum = 0;

  while (millis() - started < 1000) {
    int reading = analogRead(BUTTON_NETWORK_PIN);
    minimum = min(minimum, reading);
    maximum = max(maximum, reading);
    total += reading;
    samples++;
    delay(1);
  }

  Serial.print("min=");
  Serial.print(minimum);
  Serial.print(" max=");
  Serial.print(maximum);
  Serial.print(" average=");
  Serial.println(samples > 0 ? total / samples : 0);
}
