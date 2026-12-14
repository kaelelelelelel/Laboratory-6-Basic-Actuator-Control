#define PIN_AIN1   26  // L298N IN1
#define PIN_AIN2   27  // L298N IN2
#define PIN_NSLEEP 25  // L298N ENA (remove ENA jumper cap)
#define PIN_BUTTON 18  // Push button to GND (INPUT_PULLUP)

int lastState = HIGH;

void setup() {
  Serial.begin(115200);

  pinMode(PIN_AIN1, OUTPUT);
  pinMode(PIN_AIN2, OUTPUT);
  pinMode(PIN_NSLEEP, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  // Start in coast state (AIN1 = LOW, AIN2 = LOW), driver enabled
  digitalWrite(PIN_AIN1, LOW);
  digitalWrite(PIN_AIN2, LOW);
  digitalWrite(PIN_NSLEEP, HIGH);

  Serial.println("[LAB6] Ready. Hold button on GPIO 18 to RUN, release to COAST.");
}

void loop() {
  int currentState = digitalRead(PIN_BUTTON);

  if (currentState == LOW) {
    // Button pressed -> RUN forward
    digitalWrite(PIN_AIN1, HIGH);
    digitalWrite(PIN_AIN2, LOW);
  } else {
    // Button released -> COAST (high-Z / freewheel on H-bridge)
    digitalWrite(PIN_AIN1, LOW);
    digitalWrite(PIN_AIN2, LOW);
  }

  if (currentState != lastState) {
    lastState = currentState;
    Serial.println(currentState == LOW ? "State: RUN (IN1=HIGH, IN2=LOW)" : "State: COAST (IN1=LOW, IN2=LOW)");
  }

  delay(20); // Simple debounce
}
