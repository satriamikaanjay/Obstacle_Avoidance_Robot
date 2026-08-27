#include <Servo.h> 
#include <SoftwareSerial.h>

SoftwareSerial wemosSerial(2, 3); // RX, TX

// --- PIN MOTOR L298N ---
const int IN1 = 5; 
const int IN2 = 6;
const int IN3 = 7;
const int IN4 = 8;

// --- PIN SENSOR & SERVO ---
const int trigPin = 10; 
const int echoPin = 11; 

const int servoTaliPin = 4;        // Servo 1 (Tali)
const int servoCapitKiriPin = 9;   // Servo 2 (Capit Kiri)
const int servoCapitKananPin = 12; // Servo 3 (Capit Kanan)

Servo servoTali; 
Servo servoCapitKiri; 
Servo servoCapitKanan; 

char lastCommand = 'S'; 

// Posisi awal semua servo di tengah (90 derajat)
int sudutTali = 90; 
int sudutCapitKiri = 90;  
int sudutCapitKanan = 90; 

unsigned long timerJarak = 0; 

void setup() {
  wemosSerial.begin(9600);    
  
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(trigPin, OUTPUT); pinMode(echoPin, INPUT);
  
  servoTali.attach(servoTaliPin);
  servoCapitKiri.attach(servoCapitKiriPin);
  servoCapitKanan.attach(servoCapitKananPin);
  
  // KEMBALI KE POSISI AWAL SAAT START
  servoTali.write(sudutTali); 
  servoCapitKiri.write(sudutCapitKiri); 
  servoCapitKanan.write(sudutCapitKanan); 
  
  berhenti();
}

void loop() {
  // 1. TERIMA PERINTAH DARI WEMOS (Sangat responsif tanpa halangan)
  if (wemosSerial.available() > 0) {
    lastCommand = wemosSerial.read();
  }

  /* 
  =============================================================
  BAGIAN SENSOR JARAK DINONAKTIFKAN SEPENUHNYA (CUMA PAJANGAN)
  
  long jarakDepan = bacaJarak();
  if (millis() - timerJarak > 500) {
    wemosSerial.println(jarakDepan);
    timerJarak = millis();
  }
  =============================================================
  */

  // 2. LOGIKA PERGERAKAN MOTOR RODA & SERVO
  if (lastCommand == 'F') jalanMaju();
  else if (lastCommand == 'B') jalanMundur();
  else if (lastCommand == 'L') belokKiri();
  else if (lastCommand == 'R') belokKanan();
  else if (lastCommand == 'U') gerakkanTaliNaik();
  else if (lastCommand == 'D') gerakkanTaliTurun();
  else if (lastCommand == 'C') gerakkanCapitTutup();
  else if (lastCommand == 'O') gerakkanCapitBuka();
  else if (lastCommand == 'S') berhenti(); 
}

// --- FUNGSI SERVO TALI (SERVO 1) ---
void gerakkanTaliNaik() {
  sudutTali -= 2; // Bergerak ke Kiri
  sudutTali = constrain(sudutTali, 0, 180); // Batasi sudut aman
  servoTali.write(sudutTali);
  delay(15); // Jeda agar pergerakan mulus
}

void gerakkanTaliTurun() {
  sudutTali += 2; // Bergerak ke Kanan
  sudutTali = constrain(sudutTali, 0, 180);
  servoTali.write(sudutTali);
  delay(15);
}

// --- FUNGSI SERVO CAPIT (SERVO 2 & SERVO 3) ---
void gerakkanCapitTutup() {
  sudutCapitKiri -= 2;  // Servo 2 (Pin 9) bergerak ke Kiri
  sudutCapitKanan += 2; // Servo 3 (Pin 12) bergerak ke Kanan
  
  sudutCapitKiri = constrain(sudutCapitKiri, 0, 180);
  sudutCapitKanan = constrain(sudutCapitKanan, 0, 180);
  
  servoCapitKiri.write(sudutCapitKiri);
  servoCapitKanan.write(sudutCapitKanan);
  delay(15);
}

void gerakkanCapitBuka() {
  sudutCapitKiri += 2;  // Servo 2 (Pin 9) bergerak ke Kanan
  sudutCapitKanan -= 2; // Servo 3 (Pin 12) bergerak ke Kiri
  
  sudutCapitKiri = constrain(sudutCapitKiri, 0, 180);
  sudutCapitKanan = constrain(sudutCapitKanan, 0, 180);
  
  servoCapitKiri.write(sudutCapitKiri);
  servoCapitKanan.write(sudutCapitKanan);
  delay(15);
}


// --- FUNGSI SENSOR JARAK ---
long bacaJarak() {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long durasi = pulseIn(echoPin, HIGH, 30000); 
  if (durasi == 0) return 999; 
  return durasi * 0.034 / 2;
}

// --- FUNGSI MOTOR RODA ---
void jalanMaju() { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); }
void jalanMundur() { digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); }
void belokKanan() { digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); }
void belokKiri() { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); }
void berhenti() { digitalWrite(IN1, LOW); digitalWrite(IN2, LOW); digitalWrite(IN3, LOW); digitalWrite(IN4, LOW); }