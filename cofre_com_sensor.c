#include <Keypad.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// I2C LCD (address 0x27, 16x2)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Servos that move the safe latches
Servo safeLatch1;
Servo safeLatch2;

const int SERVO1_PIN = 9;
const int SERVO2_PIN = 13; // Pino livre escolhido para o segundo servo (ou use A3)
const int LOCKED_POS = 0;
const int UNLOCKED_POS = 90;

// Status LEDs and buzzer
const int GREEN_LED = 10;
const int RED_LED = 11;
const int BUZZER = 12;

// ===== HC-SR04 sensor =====
// Vcc -> 5V, GND -> GND (power rails)
const int TRIG_PIN = A0;
const int ECHO_PIN = A2;                 // A1 is already used by the keypad
const int DISTANCE_LIMIT = 20;           // cm: closer than this = something inside
const unsigned long SENSOR_INTERVAL = 300; // ms between readings
unsigned long lastSensorRead = 0;
// ==========================

// 4x4 keypad layout
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

// Keypad wiring: rows on D2-D5, columns on D6, D7, D8, A1
byte rowPins[ROWS] = {2, 3, 4, 5};
byte colPins[COLS] = {6, 7, 8, A1};

Keypad keypad = Keypad(
  makeKeymap(keys),
  rowPins,
  colPins,
  ROWS,
  COLS
);

const String CORRECT_PIN = "1234";

String enteredPIN = "";   // PIN typed so far
int wrongAttempts = 0;    // Counts consecutive wrong entries
bool safeOpen = false;    // Tracks if the safe is currently unlocked

void setup() {

  // Start the LCD
  lcd.init();
  lcd.backlight();

  // LEDs and buzzer start off
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);

  // Sensor pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Start with the safe locked
  safeLatch1.attach(SERVO1_PIN);
  safeLatch2.attach(SERVO2_PIN);
  safeLatch1.write(LOCKED_POS);
  safeLatch2.write(LOCKED_POS);

  showHomeScreen();
}

void loop() {

  char key = keypad.getKey();

  if (key) {

    // Short beep on every key press
    tone(BUZZER, 1000, 50);

    // Se o cofre estiver aberto, pressionar '*' tranca o cofre
    if (safeOpen) {
      if (key == '*') {
        closeSafe();
      }
      return; // Ignora digitação de PIN enquanto estiver aberto
    }

    // # = enter
    if (key == '#') {
      checkPIN();
    }

    // * = clear
    else if (key == '*') {
      enteredPIN = "";
      showHomeScreen();
    }

    // Digits only, up to 4 characters
    else if (key >= '0' && key <= '9') {

      if (enteredPIN.length() < 4) {

        enteredPIN += key;

        // Show a * for each digit entered
        lcd.setCursor(5 + enteredPIN.length() - 1, 1);
        lcd.print("*");
      }
    }
  }

  // Update the sensor status on the LCD only when closed/on home screen
  if (!safeOpen) {
    updateSensorStatus();
  }
}

// Read the HC-SR04 distance in cm (-1 = no echo)
long readDistanceCm() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  return duration / 58;
}

// Show INSIDE / EMPTY at the right side of the second LCD line
void updateSensorStatus() {

  if (millis() - lastSensorRead < SENSOR_INTERVAL) {
    return;
  }

  lastSensorRead = millis();

  long distance = readDistanceCm();
  bool somethingInside = (distance > 0 && distance <= DISTANCE_LIMIT);

  lcd.setCursor(10, 1);

  if (somethingInside) {
    lcd.print("INSIDE");
  } else {
    lcd.print("EMPTY ");
  }
}

// Draw the default screen
void showHomeScreen() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(" DIGITAL SAFE ");

  lcd.setCursor(0, 1);
  lcd.print("PIN: ");
}

// Check the entered PIN and react
void checkPIN() {

  // Correct PIN: unlock the safe
  if (enteredPIN == CORRECT_PIN) {

    wrongAttempts = 0;
    safeOpen = true;

    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("ACCESS GRANTED");

    lcd.setCursor(0, 1);
    lcd.print("PRESS * TO LOCK");

    // Success sound
    tone(BUZZER, 1500, 150);
    delay(200);
    tone(BUZZER, 2000, 200);

    // Open both latches
    safeLatch1.write(UNLOCKED_POS);
    safeLatch2.write(UNLOCKED_POS);

    enteredPIN = "";
  }

  // Wrong PIN
  else {

    wrongAttempts++;

    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WRONG PIN!");

    lcd.setCursor(0, 1);
    lcd.print("TRY AGAIN");

    // Low error tone
    tone(BUZZER, 400, 500);

    delay(1500);

    digitalWrite(RED_LED, LOW);

    enteredPIN = "";

    // After 3 wrong attempts, sound the alarm and lock out for 5 seconds
    if (wrongAttempts >= 3) {

      lcd.clear();

      lcd.setCursor(0, 0);
      lcd.print("ALARM!");

      lcd.setCursor(0, 1);
      lcd.print("WAIT 5 SEC");

      digitalWrite(RED_LED, HIGH);

      // Alternating siren tones, 1 second per loop
      for (int i = 0; i < 5; i++) {

        tone(BUZZER, 700, 400);
        delay(500);

        tone(BUZZER, 1200, 400);
        delay(500);
      }

      digitalWrite(RED_LED, LOW);

      wrongAttempts = 0;
    }

    showHomeScreen();
  }
}

// Close and lock the safe
void closeSafe() {

  safeLatch1.write(LOCKED_POS);
  safeLatch2.write(LOCKED_POS);

  safeOpen = false;

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SAFE CLOSED!");

  lcd.setCursor(0, 1);
  lcd.print("LOCKED!");

  tone(BUZZER, 1000, 200);

  delay(1500);

  enteredPIN = "";
  showHomeScreen();
}