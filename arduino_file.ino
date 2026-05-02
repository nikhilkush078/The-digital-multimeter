#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_INA219.h>
#include <Servo.h>

// --- Pin Definitions ---
const int btnUp = 8;
const int btnDown = 7;
const int btnSelect = 6;
const int ctrlPin = 2;     
const int sensePin = A0;   
const int voltPin = A1;    
const int resPin = A2;     
const int ncvPin = A6;     
const int pwmPin = 9;      
const int buzzer = 12;

// --- Constants ---
const float R1 = 1000000.0; 
const float R2 = 12200.0;
const float pullUpR = 100000.0; 

// --- Objects ---
LiquidCrystal_I2C lcd(0x27, 16, 2);
Adafruit_INA219 ina219;
Servo myServo;

// --- Navigation Variables ---
int currentMenu = 0;
bool inSubMenu = false;
const int totalModes = 7;
String modes[] = {
  "1. Voltmeter   ", 
  "2. Current/Pwr ", 
  "3. Resistance  ", 
  "4. Transistor  ", 
  "5. NCV Detector", 
  "6. PWM Gen     ", 
  "7. Servo Test  "
};

void setup() {
  pinMode(btnUp, INPUT_PULLUP);
  pinMode(btnDown, INPUT_PULLUP);
  pinMode(btnSelect, INPUT_PULLUP);
  pinMode(ctrlPin, OUTPUT);
  pinMode(buzzer, OUTPUT);
  
  lcd.init();
  lcd.backlight();
  ina219.begin();
  
  lcd.setCursor(0, 0);
  lcd.print("  SATI  ENGG  ");
  lcd.setCursor(0, 1);
  lcd.print(" DIGITAL METER ");
  delay(2000);
  lcd.clear();
}

void loop() {
  // Check for Select Button to toggle Menu/Submenu
  if (digitalRead(btnSelect) == LOW) {
    delay(200); // Debounce
    inSubMenu = !inSubMenu; 
    lcd.clear();
    
    if (!inSubMenu) {
      myServo.detach(); 
      digitalWrite(buzzer, LOW);
      analogWrite(pwmPin, 0); // Reset PWM
    }
    while(digitalRead(btnSelect) == LOW); // Wait for button release
    delay(100);
  }

  if (!inSubMenu) {
    displayVerticalMenu();
  } else {
    runSelectedMode();
  }
}

// --- VERTICAL MENU SCROLLING ---
void displayVerticalMenu() {
  // Line 1: Show current selection with an arrow
  lcd.setCursor(0, 0);
  lcd.print(">"); 
  lcd.print(modes[currentMenu]);

  // Line 2: Show the next item in the list
  int nextItem = (currentMenu + 1) % totalModes;
  lcd.setCursor(0, 1);
  lcd.print(" "); // No arrow for the next one
  lcd.print(modes[nextItem]);

  // Handle Scrolling
  if (digitalRead(btnUp) == LOW) {
    currentMenu = (currentMenu - 1 + totalModes) % totalModes;
    delay(200);
    lcd.clear();
  }
  if (digitalRead(btnDown) == LOW) {
    currentMenu = (currentMenu + 1) % totalModes;
    delay(200);
    lcd.clear();
  }
}

void runSelectedMode() {
  switch (currentMenu) {
    case 0: runVoltmeter(); break;
    case 1: runCurrent(); break;
    case 2: runResistance(); break;
    case 3: runTransistor(); break;
    case 4: runNCV(); break;
    case 5: runPWM(); break;
    case 6: runServo(); break;
  }
}

// --- 1. VOLTMETER ---
void runVoltmeter() {
  int val = analogRead(voltPin);
  float vOut = (val * 5.0) / 1023.0;
  float vIn = vOut / (R2 / (R1 + R2));
  
  lcd.setCursor(0, 0);
  lcd.print("VOLTAGE (A1):   ");
  lcd.setCursor(0, 1);
  lcd.print(vIn, 2);
  lcd.print(" Volts       ");
}

// --- 2. CURRENT & POWER (INA219) ---
void runCurrent() {
  float busvoltage = ina219.getBusVoltage_V();
  float current_mA = ina219.getCurrent_mA();
  float power_mW = ina219.getPower_mW();

  lcd.setCursor(0, 0);
  lcd.print(busvoltage, 1); lcd.print("V ");
  lcd.print(current_mA, 0); lcd.print("mA      ");
  lcd.setCursor(0, 1);
  lcd.print("P: "); lcd.print(power_mW, 0); lcd.print("mW        ");
}

// --- 3. RESISTANCE & CONTINUITY ---
void runResistance() {
  int raw = analogRead(resPin);
  if (raw >= 1022) {
    lcd.setCursor(0, 0);
    lcd.print("PLEASE CONNECT  ");
    lcd.setCursor(0, 1);
    lcd.print("TERMINALS       ");
  } else {
    float vOut = (raw * 5.0) / 1024.0;
    float res = pullUpR * (vOut / (5.0 - vOut));
    
    lcd.setCursor(0, 0);
    lcd.print("Res: ");
    if (res > 1000) { lcd.print(res/1000.0, 2); lcd.print("k "); }
    else { lcd.print(res, 1); lcd.print(" R "); }

    if (raw < 10) { 
      lcd.setCursor(0, 1);
      lcd.print("CONTINUITY OK!  ");
      digitalWrite(buzzer, HIGH);
    } else {
      lcd.setCursor(0, 1);
      lcd.print("                ");
      digitalWrite(buzzer, LOW);
    }
  }
}

// --- 4. TRANSISTOR TESTER ---
void runTransistor() {
  digitalWrite(ctrlPin, HIGH);
  delay(50); 
  int valHigh = analogRead(sensePin);
  digitalWrite(ctrlPin, LOW);
  delay(50); 
  int valLow = analogRead(sensePin);

  lcd.setCursor(0, 0);
  lcd.print("H:"); lcd.print(valHigh);
  lcd.print(" L:"); lcd.print(valLow);
  lcd.print("    ");
  
  lcd.setCursor(0, 1);
  if (valHigh > 900 && valLow > 900) lcd.print("NO COMPONENT/OC");
  else if (valHigh < 150 && valLow < 150) lcd.print("SHORT/ERROR    ");
  else if (valHigh < (valLow - 200)) {
    lcd.print(valHigh < 1 ? "N-CHAN MOSFET  " : "NPN TRANSISTOR ");
  }
  else if (valLow < (valHigh - 200)) {
    lcd.print(valLow < 50 ? "P-CHAN MOSFET  " : "PNP TRANSISTOR ");
  }
  else lcd.print("UNKNOWN/WEAK   ");
}

// --- 5. NCV DETECTOR ---
void runNCV() {
  int ncvVal = analogRead(ncvPin);
  if (ncvVal < 300) {
    lcd.setCursor(0, 0);
    lcd.print("VOLTAGE DETECT! ");
    lcd.setCursor(0, 1);
    lcd.print("!!!! BUZZER !!!!");
    digitalWrite(buzzer, HIGH);
    delay(2000); 
    digitalWrite(buzzer, LOW);
    lcd.clear(); // Clear after alert
  } else {
    lcd.setCursor(0, 0);
    lcd.print("NCV SCANNING... ");
    lcd.setCursor(0, 1);
    lcd.print("STATUS: SAFE    ");
  }
}

// --- 6. PWM GENERATOR ---
int pwmVal = 127;
void runPWM() {
  if (digitalRead(btnUp) == LOW) { pwmVal = min(pwmVal + 5, 255); delay(50); }
  if (digitalRead(btnDown) == LOW) { pwmVal = max(pwmVal - 5, 0); delay(50); }
  
  analogWrite(pwmPin, pwmVal);
  lcd.setCursor(0, 0);
  lcd.print("PWM Generator   ");
  lcd.setCursor(0, 1);
  lcd.print("Duty: "); lcd.print(map(pwmVal, 0, 255, 0, 100)); lcd.print("%      ");
}

// --- 7. SERVO TEST ---
int angle = 90;
void runServo() {
  if (!myServo.attached()) myServo.attach(pwmPin);
  if (digitalRead(btnUp) == LOW) { angle = min(angle + 5, 180); delay(50); }
  if (digitalRead(btnDown) == LOW) { angle = max(angle - 5, 0); delay(50); }
  
  myServo.write(angle);
  lcd.setCursor(0, 0);
  lcd.print("Servo Degree:   ");
  lcd.setCursor(0, 1);
  lcd.print("Angle: "); lcd.print(angle); lcd.print(" deg    ");
}