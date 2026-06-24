/*
  Program: Auto-Scan & Fire System
  ESP32 + HC-SR04 + L298N + DC Motor + SG90
  Board: ESP32 Dev Module
*/

#include <ESP32Servo.h>

// ===== PIN DEFINITION =====
#define IN1   25
#define IN2   26
#define ENA   27
#define SERVO_PIN 13
#define TRIG_PIN  5 //hijau
#define ECHO_PIN  18 //biru 

// ===== PARAMETER =====
const int   STEP_DELAY      = 50;   // ms per step
const int   MAX_STEP        = 30;   // jumlah step tiap arah
const float JARAK_DETEKSI   = 200.0; // cm
const unsigned long COOLDOWN_TEMBAK = 2000; // ms

Servo myServo;

// ===== STATE SCANNING =====
// arah: true = kanan, false = kiri
bool arahKanan = true;
int  stepCounter = 0;
unsigned long lastStepTime = 0;

// ===== STATE TEMBAK =====
unsigned long lastFireTime = 0;
bool sedangMenembak = false;

// ===== STATE SISTEM =====
bool motorBerhenti = false;

void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Setup servo (ESP32Servo)
  ESP32PWM::allocateTimer(0);
  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2400);
  myServo.write(0);

  ledcAttach(ENA, 5000, 8); // PWM untuk ENA (kecepatan motor)

  hentikanMotor();

  Serial.println("Sistem siap. Memulai scanning...");
}

void loop() {
  float jarak = getDistance();

  Serial.print("Jarak: ");
  Serial.print(jarak);
  Serial.print(" cm | Status: ");

  if (jarak > 0 && jarak <= JARAK_DETEKSI) {
    // ===== TARGET TERDETEKSI =====
    Serial.println("TARGET TERDETEKSI - Motor berhenti");

    hentikanMotor();
    motorBerhenti = true;

    unsigned long now = millis();
    if (now - lastFireTime >= COOLDOWN_TEMBAK) {
      fireWeapon();
      lastFireTime = now;
    }

  } else {
    // ===== TIDAK ADA TARGET =====
    Serial.println("Scanning...");

    motorBerhenti = false;
    jalankanScanning();
  }
}

// =========================================================
// FUNGSI: BACA JARAK ULTRASONIK
// =========================================================
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // timeout 30ms
  if (duration == 0) {
    return -1; // tidak ada pantulan / di luar jangkauan
  }

  float distance = duration * 0.034 / 2.0;
  return distance;
}

// =========================================================
// FUNGSI: TEMBAK (SERVO 0 -> 25 -> 0)
// =========================================================
void fireWeapon() {
  Serial.println(">> MENEMBAK!");
  myServo.write(25);
  delay(300);
  myServo.write(0);
  delay(200);
}

// =========================================================
// FUNGSI: PUTAR KANAN
// =========================================================
void putarKanan() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  ledcWrite(ENA, 250); // kecepatan motor (0-255)
}

// =========================================================
// FUNGSI: PUTAR KIRI
// =========================================================
void putarKiri() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  ledcWrite(ENA, 250);
}

// =========================================================
// FUNGSI: HENTIKAN MOTOR
// =========================================================
void hentikanMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  ledcWrite(ENA, 0);
}

// =========================================================
// FUNGSI: LOGIKA SCANNING (NON-BLOCKING, MELANJUTKAN STEP TERAKHIR)
// =========================================================
void jalankanScanning() {
  unsigned long now = millis();

  if (now - lastStepTime >= STEP_DELAY) {
    lastStepTime = now;

    if (arahKanan) {
      putarKanan();
      stepCounter++;
      if (stepCounter >= MAX_STEP) {
        arahKanan = false; // ganti arah ke kiri
        stepCounter = 0;
      }
    } else {
      putarKiri();
      stepCounter++;
      if (stepCounter >= MAX_STEP) {
        arahKanan = true; // ganti arah ke kanan
        stepCounter = 0;
      }
    }
  }
}