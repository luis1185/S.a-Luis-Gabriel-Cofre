#include <Keypad.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>


// LCD I2C
LiquidCrystal_I2C lcd(0x27, 16, 2);


// DOIS SERVOMOTORES
Servo safeLatch1;
Servo safeLatch2;


const int SERVO1_PIN = 9;
const int SERVO2_PIN = 13;


const int LOCKED_POS = 0;
const int UNLOCKED_POS = 90;


// SENHAS
const String OPEN_PIN = "1234";
const String CLOSE_PIN = "5678";


// LEDs e buzzer
const int GREEN_LED = 10;
const int RED_LED = 11;
const int BUZZER = 12;


// SENSOR ULTRASSÔNICO
const int TRIG_PIN = A0;
const int ECHO_PIN = A2;


const int DISTANCE_LIMIT = 20;
const unsigned long SENSOR_INTERVAL = 300;
unsigned long lastSensorRead = 0;


// TECLADO 4x4
const byte ROWS = 4;
const byte COLS = 4;


char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};


byte rowPins[ROWS] = {2, 3, 4, 5};
byte colPins[COLS] = {6, 7, 8, A1};


Keypad keypad = Keypad(
  makeKeymap(keys),
  rowPins,
  colPins,
  ROWS,
  COLS
);


String enteredPIN = "";
int wrongAttempts = 0;


// ESTADO DO COFRE
bool safeOpen = false;




// =================================
// CONTROLE DOS DOIS SERVOS
// =================================


void openSafe() {


  safeLatch1.write(UNLOCKED_POS);
  safeLatch2.write(UNLOCKED_POS);


  safeOpen = true;


  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);


  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("ACCESS GRANTED");


  lcd.setCursor(0, 1);
  lcd.print("SAFE OPEN!");


  tone(BUZZER, 1500, 150);
  delay(200);
  tone(BUZZER, 2000, 200);


  delay(1500);


  digitalWrite(GREEN_LED, LOW);


  enteredPIN = "";


  showHomeScreen();
}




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




// =================================
// CONFIGURACAO INICIAL
// =================================


void setup() {


  lcd.init();
  lcd.backlight();


  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);


  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);


  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);


  // LIGA OS DOIS SERVOS
  safeLatch1.attach(SERVO1_PIN);
  safeLatch2.attach(SERVO2_PIN);


  // COMECA COM O COFRE FECHADO
  safeLatch1.write(LOCKED_POS);
  safeLatch2.write(LOCKED_POS);


  safeOpen = false;


  showHomeScreen();
}




// =================================
// LOOP PRINCIPAL
// =================================


void loop() {


  char key = keypad.getKey();


  if (key) {


    tone(BUZZER, 1000, 50);


    // CONFIRMAR SENHA
    if (key == '#') {


      checkPIN();


    }


    // APAGAR SENHA
    else if (key == '*') {


      enteredPIN = "";
      showHomeScreen();


    }


    // DIGITAR NUMEROS
    else if (key >= '0' && key <= '9') {


      if (enteredPIN.length() < 4) {


        enteredPIN += key;


        lcd.setCursor(5 + enteredPIN.length() - 1, 1);
        lcd.print("*");


      }
    }
  }


  updateSensorStatus();
}




// =================================
// SENSOR ULTRASSONICO
// =================================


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




void updateSensorStatus() {


  if (millis() - lastSensorRead < SENSOR_INTERVAL) {
    return;
  }


  lastSensorRead = millis();


  long distance = readDistanceCm();


  bool somethingInside =
    (distance > 0 && distance <= DISTANCE_LIMIT);


  lcd.setCursor(10, 1);


  if (somethingInside) {


    lcd.print("INSIDE");


  } else {


    lcd.print("EMPTY ");


  }
}




// =================================
// TELA INICIAL
// =================================


void showHomeScreen() {


  lcd.clear();


  lcd.setCursor(0, 0);
  lcd.print(" DIGITAL SAFE ");


  lcd.setCursor(0, 1);
  lcd.print("PIN: ");


}




// =================================
// VERIFICAR SENHA
// =================================


void checkPIN() {


  // SENHA PARA ABRIR
  if (enteredPIN == OPEN_PIN) {


    wrongAttempts = 0;


    if (!safeOpen) {


      openSafe();


    } else {


      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("SAFE ALREADY");


      lcd.setCursor(0, 1);
      lcd.print("OPEN!");


      delay(1500);


      enteredPIN = "";
      showHomeScreen();


    }


  }


  // SENHA PARA FECHAR
  else if (enteredPIN == CLOSE_PIN) {


    wrongAttempts = 0;


    if (safeOpen) {


      closeSafe();


    } else {


      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("SAFE IS");


      lcd.setCursor(0, 1);
      lcd.print("ALREADY CLOSED");


      delay(1500);


      enteredPIN = "";
      showHomeScreen();


    }


  }


  // SENHA ERRADA
  else {


    wrongAttempts++;


    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);


    lcd.clear();


    lcd.setCursor(0, 0);
    lcd.print("WRONG PIN!");


    lcd.setCursor(0, 1);
    lcd.print("TRY AGAIN");


    tone(BUZZER, 400, 500);


    delay(1500);


    digitalWrite(RED_LED, LOW);


    enteredPIN = "";


    // TRES TENTATIVAS ERRADAS
    if (wrongAttempts >= 3) {


      lcd.clear();


      lcd.setCursor(0, 0);
      lcd.print("ALARM!");


      lcd.setCursor(0, 1);
      lcd.print("WAIT 5 SEC");


      digitalWrite(RED_LED, HIGH);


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
