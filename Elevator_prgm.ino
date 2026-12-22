#include <Wire.h> 
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// --- Moteur principal de l'ascenseur ---
const int IN3 = 10; 
const int IN4 = 11; 
const int ENB = 13; 

// --- moteur de porte ---
const int IN1 = 8; 
const int IN2 = 9; 
const int ENA = 12; 

// --- Capteurs de sol et boutons ---
const int sensor1 = A0; 
const int sensor2 = A1; 
const int sensor3 = A2; 
const int button1 = A3; 
const int button2 = A4; 
const int button3 = A5; 

// --- fin course de la porte ---
const int limitOpen = A8;  
const int limitClose = A9; 

// --- variables du système ---
int currentFloor = 1; 
int targetFloor = 0; 
String statusMsg = "Stationary";

// --- Variables de planification des commandes ---
bool floorRequests[4] = {false, false, false, false}; 
unsigned long waitStartTime = 0;
bool isWaitingForPassengers = false;
bool systemHasActiveRequests = false;

// les fonctions
void updateStatus();
void closeDoor();
void openDoor();
void stopDoor();
void moveUp();
void moveDown();
void stopMotor();
int getClosestRequestedFloor();
bool hasAnyRequests();

void setup() {
  lcd.init();
  lcd.backlight();
  
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT); pinMode(ENA, OUTPUT);

  pinMode(sensor1, INPUT_PULLUP); pinMode(sensor2, INPUT_PULLUP); pinMode(sensor3, INPUT_PULLUP);
  pinMode(button1, INPUT_PULLUP); pinMode(button2, INPUT_PULLUP); pinMode(button3, INPUT_PULLUP);
  pinMode(limitOpen, INPUT_PULLUP); 
  pinMode(limitClose, INPUT_PULLUP);

  analogWrite(ENB, 250); 
  Serial.begin(9600);
}

void loop() {
  updateStatus();        // Mises à jour continues de l'emplacement et de l'écran de l'ascenseur
  
  // 1. Enregistrement de la commande
  if (digitalRead(button1) == LOW) { 
    if(!floorRequests[1] && currentFloor != 1) { floorRequests[1] = true; if(!isWaitingForPassengers && targetFloor == 0) { waitStartTime = millis();
     isWaitingForPassengers = true; } }
  }
  if (digitalRead(button2) == LOW) { 
    if(!floorRequests[2] && currentFloor != 2) { floorRequests[2] = true; if(!isWaitingForPassengers && targetFloor == 0) { waitStartTime = millis();
     isWaitingForPassengers = true; } }
  }
  if (digitalRead(button3) == LOW) { 
    if(!floorRequests[3] && currentFloor != 3) { floorRequests[3] = true; if(!isWaitingForPassengers && targetFloor == 0) { waitStartTime = millis();
     isWaitingForPassengers = true; } }
  }

  // 2. Phase d'attente (5 secondes)
  if (isWaitingForPassengers) {
    statusMsg = "Waiting...  ";
    if (millis() - waitStartTime >= 5000) { 
      isWaitingForPassengers = false;
      targetFloor = getClosestRequestedFloor();
    }
  }

  // 3. Gestion des mouvements d'ascenseur après identification de la cible la plus proche
  if (targetFloor > 0) {
    if (targetFloor == currentFloor) {
      stopMotor(); 
      openDoor();
      floorRequests[targetFloor] = false; 
      targetFloor = 0; 
      
      if (hasAnyRequests()) {
        waitStartTime = millis();
        isWaitingForPassengers = true;
      } else {
        statusMsg = "Stationary  ";
      }
    } 
    else {
      // Fermez d'abord la porte si elle n'est pas complètement fermée
      if (digitalRead(limitClose) == HIGH) { 
        closeDoor(); 
      }
      
      // L'ascenseur se mettra en marche une fois la porte fermée
      if (digitalRead(limitClose) == LOW) {
        if (targetFloor > currentFloor) {
          statusMsg = "Moving UP  ";
          moveUp();
        } else if (targetFloor < currentFloor) {
          statusMsg = "Moving DOWN";
          moveDown();
        }
      }
    }
  }
}

// --- Algorithme de calcul et de sélection de l'étage le plus proche ---
int getClosestRequestedFloor() {
  int closestFloor = 0;
  int minDistance = 999; 

  for (int i = 1; i <= 3; i++) {
    if (floorRequests[i]) {
      int distance = abs(currentFloor - i); 
      if (distance < minDistance) {
        minDistance = distance;
        closestFloor = i;
      }
    }
  }
  return closestFloor;
}

// --- Fonction permettant de vérifier s'il existe des requêtes en attente ---
bool hasAnyRequests() {
  for (int i = 1; i <= 3; i++) {
    if (floorRequests[i]) return true;
  }
  return false;
}

// --- Fonction de mise à jour de l'état et lecture des capteurs et de l'écran---
void updateStatus() {
  if (digitalRead(sensor1) == LOW) currentFloor = 1;
  if (digitalRead(sensor2) == LOW) currentFloor = 2;
  if (digitalRead(sensor3) == LOW) currentFloor = 3;

  lcd.setCursor(0, 0);
  lcd.print("Floor:");
  lcd.print(currentFloor);
  lcd.print(" Target:");
  lcd.print(targetFloor);
  lcd.print("  "); 
  
  lcd.setCursor(0, 1);
  lcd.print("Stat: ");
  lcd.print(statusMsg);
  lcd.print("     ");
}

// --- fonction de fermeture de porte ---
void closeDoor() {
  statusMsg = "Closing Door";
  updateStatus();
  while(digitalRead(limitClose) == HIGH) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    analogWrite(ENA, 50);
    updateStatus();       
  }
  stopDoor();
  delay(400); 
}

// --- fonction d'ouverture de porte ---
void openDoor() {
  statusMsg = "Opening Door";
  updateStatus();
  while(digitalRead(limitOpen) == HIGH) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, 50);
    updateStatus(); 
  }
  stopDoor();
  delay(400);
}

void stopDoor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);
}

void moveUp() {
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENB, 250); 
}

void moveDown() {
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENB, 250); 
}

void stopMotor() {
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENB, 0);   
}