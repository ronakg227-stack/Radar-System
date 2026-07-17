/*
 * ============================================================
 *  RADAR-BASED OBJECT DETECTION SYSTEM
 *  Author : Ronak Gupta | B.Tech ECE, Delhi Technological University
 *  Hardware: Arduino Uno + HC-SR04 Ultrasonic Sensor
 *  Description:
 *    Real-time object detection and distance estimation using
 *    ultrasonic sensing. A synchronized polling loop minimizes
 *    latency and ensures stable, low-overhead proximity monitoring.
 *    Applicable to surveillance, obstacle detection, and robotics.
 * ============================================================
 *
 * CIRCUIT CONNECTIONS:
 *  HC-SR04  →  Arduino Uno
 *  VCC      →  5V
 *  GND      →  GND
 *  TRIG     →  Pin 9
 *  ECHO     →  Pin 10
 *
 *  Optional LED indicator:
 *  LED (+)  →  Pin 13 (via 220Ω resistor)
 *  LED (-)  →  GND
 *
 * ============================================================
 */

// ── Pin Definitions ──────────────────────────────────────────
#define TRIG_PIN     9       // Trigger pin: sends ultrasonic pulse
#define ECHO_PIN     10      // Echo pin: receives reflected pulse
#define LED_PIN      13      // Onboard LED — object detected indicator

// ── Detection Thresholds ─────────────────────────────────────
#define NEAR_THRESHOLD    20   // cm — ALERT zone (very close)
#define MID_THRESHOLD     50   // cm — WARNING zone
#define FAR_THRESHOLD     100  // cm — DETECTION zone (max useful range)
#define NO_OBJECT         400  // cm — beyond this = no object detected

// ── Timing Constants ─────────────────────────────────────────
#define POLL_INTERVAL_MS  50   // Polling loop interval (50ms = 20Hz refresh)
#define PULSE_TIMEOUT_US  25000  // Max echo wait time (microseconds)

// ── Global State ─────────────────────────────────────────────
unsigned long lastPollTime = 0;
float         lastDistance  = 0.0;
int           detectionZone = 0;   // 0=none, 1=far, 2=mid, 3=near

// ── Function Declarations ────────────────────────────────────
float measureDistance();
int   classifyZone(float distance);
void  reportToSerial(float distance, int zone);
void  updateLED(int zone);

// =============================================================
void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN,  OUTPUT);

  // Ensure trigger starts LOW
  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(LED_PIN,  LOW);

  Serial.println("============================================");
  Serial.println("  RADAR-BASED OBJECT DETECTION SYSTEM");
  Serial.println("  Author: Ronak Gupta | DTU ECE");
  Serial.println("============================================");
  Serial.println("Distance(cm) | Zone      | Status");
  Serial.println("-------------|-----------|------------------");

  delay(500);  // Sensor warm-up
}

// =============================================================
// MAIN LOOP — Synchronized polling at fixed POLL_INTERVAL_MS
// This approach minimizes latency while keeping CPU overhead low.
// Non-blocking: uses millis() instead of delay() so no other
// processing is blocked between measurements.
// =============================================================
void loop() {
  unsigned long currentTime = millis();

  // Synchronized polling — only measure when interval has elapsed
  if (currentTime - lastPollTime >= POLL_INTERVAL_MS) {
    lastPollTime = currentTime;

    // Measure distance
    float distance = measureDistance();

    // Classify into detection zone
    int zone = classifyZone(distance);

    // Output to Serial Monitor
    reportToSerial(distance, zone);

    // Update LED indicator
    updateLED(zone);

    // Store last reading for trend analysis (extendable)
    lastDistance  = distance;
    detectionZone = zone;
  }

  // Additional processing can go here without blocking the sensor
  // e.g., wireless transmission, servo control, logging, etc.
}

// =============================================================
// measureDistance()
//  Sends a 10µs pulse on TRIG_PIN, measures echo duration,
//  converts to distance using speed of sound (340 m/s at ~20°C).
//  Formula: distance = (echo_duration × 0.0343) / 2
//  Returns: distance in centimetres (float)
//           Returns NO_OBJECT if echo times out
// =============================================================
float measureDistance() {
  // Ensure TRIG is LOW before pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  // Send 10µs HIGH pulse
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Measure echo duration (with timeout to prevent hang)
  long echoDuration = pulseIn(ECHO_PIN, HIGH, PULSE_TIMEOUT_US);

  // Timeout → no object detected
  if (echoDuration == 0) {
    return (float)NO_OBJECT;
  }

  // Convert to cm: (duration × speed_of_sound) / 2
  // Speed of sound = 0.0343 cm/µs at ~20°C
  float distanceCm = (echoDuration * 0.0343) / 2.0;

  return distanceCm;
}

// =============================================================
// classifyZone()
//  Classifies measured distance into proximity zones.
//  Returns:
//    0 = No object (beyond FAR_THRESHOLD)
//    1 = Far zone   (FAR_THRESHOLD  > d > MID_THRESHOLD)
//    2 = Mid zone   (MID_THRESHOLD  > d > NEAR_THRESHOLD)
//    3 = Near zone  (d <= NEAR_THRESHOLD — ALERT)
// =============================================================
int classifyZone(float distance) {
  if (distance >= FAR_THRESHOLD)  return 0;
  if (distance >= MID_THRESHOLD)  return 1;
  if (distance >= NEAR_THRESHOLD) return 2;
  return 3;  // NEAR — closest zone
}

// =============================================================
// reportToSerial()
//  Prints formatted distance and zone information to Serial.
//  Output is structured for easy parsing by a Python/Processing
//  visualiser or data logger connected over USB.
// =============================================================
void reportToSerial(float distance, int zone) {
  const char* zoneLabels[] = {"NONE", "FAR", "MID", "NEAR"};
  const char* statusLabels[] = {
    "No object detected",
    "Object detected — far",
    "Object approaching — warning",
    "Object very close — ALERT!"
  };

  if (distance >= NO_OBJECT) {
    Serial.println("---          | NONE      | No object detected");
    return;
  }

  // Print distance
  Serial.print(distance, 1);
  Serial.print(" cm");

  // Padding for alignment
  if (distance < 10)   Serial.print("     ");
  else if (distance < 100) Serial.print("    ");
  else Serial.print("   ");

  Serial.print("| ");
  Serial.print(zoneLabels[zone]);

  // Padding
  for (int i = strlen(zoneLabels[zone]); i < 9; i++) Serial.print(" ");
  Serial.print("| ");

  Serial.println(statusLabels[zone]);
}

// =============================================================
// updateLED()
//  Controls onboard LED based on detection zone:
//    NONE / FAR → LED OFF
//    MID        → LED ON (steady)
//    NEAR       → LED BLINKS FAST (alert)
// =============================================================
void updateLED(int zone) {
  switch (zone) {
    case 0:   // No object
    case 1:   // Far
      digitalWrite(LED_PIN, LOW);
      break;

    case 2:   // Mid — steady ON
      digitalWrite(LED_PIN, HIGH);
      break;

    case 3:   // Near — fast blink (alert)
      digitalWrite(LED_PIN, HIGH);
      delay(80);
      digitalWrite(LED_PIN, LOW);
      delay(80);
      // Note: this adds ~160ms latency in NEAR zone
      // For production, replace with non-blocking millis() blink
      break;
  }
}
