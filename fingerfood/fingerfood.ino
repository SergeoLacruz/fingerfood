// Fingerabdruck Passwort Eingabe über USB HID Keyboard Emulator
// fingerprint usb hid keyboard
// USB Macro Keypad 
// shortcuts key fingerprint
// https://esp8266-server.de/fingerprint.html
// Arduino Leonardo Micro + FPC1021A fingerprint ID809
// Die Makros und Texte zum Fingerabdrucken befinden sich im "Makros.h"
// Bitte vorher das Sketsh "Fingerprint_Einlesen.ino" laden und die Finger im Sensor registrieren.

#include <stdint.h>
#include <Adafruit_Fingerprint.h>
#include "KeyboardDE.h"           // Speziel für Deutsche Tastaturbelegung
#include <EEPROM.h>

#define TouchSensor 2             // Pin für Fingererkennung
#define ProgLED     3             // Programming Mode Indicator LED
#define ProgButton  4             // Button to enter prog mode during power on
#define active_low  1             // 0- FPC1021A, 1- R503 
#define PW_SIZE     32
#define MAX_MESSAGE 40            // max length of command line
#define MAX_PASSWORDS 10          // max number of of passwords the system can hold

Adafruit_Fingerprint finger   = Adafruit_Fingerprint(&Serial1,0x00000000);

#include <Hash.h>
#include <SHA256.h>

//------------------------------------- ReadPWFromEEPROM ----------------------------------
// Need to check for max index

String ReadPWFromEEPROM(uint8_t index){
  uint8_t i;
  char data[PW_SIZE + 2];

  for (i=0; i<PW_SIZE; i++){
    data[i] = EEPROM.read((PW_SIZE*index) + i);
  }
  data[i] = '\0';
  return String(data);
}
//------------------------------------- ReadPWFromEEPROM ----------------------------------
// Need to check for max index

void ReadPWFromEEPROM2(uint8_t index, char *buffer){
  uint8_t i;

  for (i=0; i<PW_SIZE; i++){
    buffer[i] = EEPROM.read((PW_SIZE*index) + i);
  }
  buffer[i] = '\0';
}
//------------------------------------- WritePWToEEPROM ----------------------------------
// Need to check for max index
void WritePWToEEPROM(uint8_t index, String PW){
  uint8_t i;
  
  for (i=0; i<PW_SIZE; i++){
    EEPROM.write((PW_SIZE*index) + i, PW[i]);
  }
}
//------------------------------------ ReadCommand ---------------------------------------
void ReadCommand(char *buffer){
  uint8_t index = 0;
  char inch;
  
  while (1) {
    if (Serial.available() >0){
      inch = Serial.read();
      if (inch == '\r') {                    // CR
        Serial.println();
        return;
      } else if (inch == '\b'){              // Backspace
        if (index > 0) {
          index--;
          buffer[index] = 0;
          Serial.print('\b');
        }
      } else if (index < MAX_MESSAGE-1) {
          Serial.print(inch);
          buffer[index++] = inch;
          buffer[index] = 0;
      }
    } 
  }
}

//-------------------------------------- PrintHelp ---------------------------------------------
void PrintHelp(){
  Serial.println("Usage:");
  Serial.println("exit      Exit admin interface");
  Serial.println("rfp id    Register fingerprint to id");
  Serial.println("dpw       Delete all passwords");
  Serial.println("rpw       Show all passwords");
  Serial.println("wpw password index      Enter password at index");
  Serial.println("    index:      1-9");
  Serial.println("    use §w0xb0; for CR at the end ow password");
  Serial.println("spw password  Set sensor password (0x00000000");
  Serial.println("apw password  Set admin password");
}

//-------------------------------------- enterProgmode ----------------------------------------
// Here we programm fingerprints and passwords
void enterProgmode(){
  int result, index_int, i;
  char commandBuffer[MAX_MESSAGE];
  char *command, *pw, *index;
  SHA256 sha256;
  Hash *hash = &sha256;
  uint8_t hashChars[PW_SIZE];


  // Wait for serial connection to be established
  // timeout !!!
  while (!Serial){
    digitalWrite(ProgLED,HIGH);
    delay(500);
    digitalWrite(ProgLED,LOW);
    delay(500);
  }              
  digitalWrite(ProgLED,HIGH);
  Serial.println("Welcome to the fingerfood amin interface.");
  while(memcmp(hashChars, commandBuffer, PW_SIZE) != 0){
    Serial.print("Password: ");
    ReadCommand(commandBuffer);
    hash->reset();
    hash->update(commandBuffer, strlen(commandBuffer));
    hash->finalize(hashChars, sizeof(hashChars));
    ReadPWFromEEPROM2(MAX_PASSWORDS+1, commandBuffer);
  }
  Serial.println("OK");
  while(1){
    commandBuffer[0]=0;

    Serial.print("> ");
    ReadCommand(commandBuffer);
    //Serial.print("you entered ");
    //Serial.println(commandBuffer);

    command = strtok(commandBuffer, " ");
//----------------------------------------------- exit exit admin interface
    if (strcmp(command, "exit") ==0){
      Serial.println("Exit admin interface. Bye");
      digitalWrite(ProgLED, LOW);
      return;
//----------------------------------------------- count show number if fingerprints in sensor
    } else if (strcmp(command, "count") ==0){
      result = finger.getTemplateCount();
      if (result == FINGERPRINT_OK) {
        Serial.println(finger.templateCount);
      } else {
        Serial.print("error ");
        Serial.println(result);
      }
//----------------------------------------------- rpw read all passwords password
    } else if (strcmp(command, "rpw") == 0) {
      for(i=0; i<MAX_PASSWORDS+2; i++){
        Serial.print(i+1);
        Serial.print(" ");
        ReadPWFromEEPROM2(i, commandBuffer);
        Serial.println(commandBuffer);
      }
//----------------------------------------------- wpw add password
    } else if (strcmp(command, "wpw") == 0 ){
      pw = strtok(NULL, " ");
      if((pw == NULL) || strlen(pw) > 30) {
        PrintHelp();
        continue;
      }
      index = strtok(NULL, " ");
      if(index == NULL){
        PrintHelp();
        continue;
      }
      index_int = atoi(index);
      if((index_int == 0) || (index_int > MAX_PASSWORDS - 1)){
        PrintHelp();
        continue;
      }
      WritePWToEEPROM(index_int-1, pw);
      Serial.println("Done");
//----------------------------------------------- spw set sensor password
    } else if (strcmp(command, "spw") == 0 ){
      pw = strtok(NULL, " ");
      if((pw == NULL) || strlen(pw) > 10){
        PrintHelp();
        continue;
      }
      WritePWToEEPROM(MAX_PASSWORDS, pw);
      Serial.println("Done");
//----------------------------------------------- rfp register fingerprint
    } else if (strcmp(command, "rfp") == 0 ){
      index = strtok(NULL, " ");
      if(index == NULL){
        PrintHelp();
        continue;
      }
      index_int = atoi(index);
      if((index_int == 0) || (index_int > MAX_PASSWORDS - 1)){
        PrintHelp();
        continue;
      }
      while (!getFingerprintEnroll(index_int)){
        delay(100);
      }
//----------------------------------------------- dfp delete fingerprint
    } else if (strcmp(command, "dfp") == 0 ){
      index = strtok(NULL, " ");
      if(index == NULL){
        PrintHelp();
        continue;
      }
      index_int = atoi(index);
      if((index_int == 0) || (index_int > MAX_PASSWORDS - 1)){
        PrintHelp();
        continue;
      }
      deleteFingerprint(index_int);
//----------------------------------------------- dpw delete all passwords
    } else if ( strcmp(command, "dpw") ==0) {
      for(i=0; i<MAX_PASSWORDS; i++){
          WritePWToEEPROM(i, "");
      }
//----------------------------------------------- apw set admin password
    } else if ( strcmp(command, "apw") ==0) {
      
      pw = strtok(NULL, " ");
      if((pw == NULL) || strlen(pw) > PW_SIZE){
        PrintHelp();
        continue;
      }
      hash->reset();
      hash->update(pw, strlen(pw));
      hash->finalize(hashChars, sizeof(hashChars));
//      for(i=0; i<PW_SIZE; i++){
//        Serial.print(value[i], HEX);
//        Serial.print(";");
//      }
//      Serial.println();
      WritePWToEEPROM(MAX_PASSWORDS+1, hashChars);
//----------------------------------------------- info get sensor info
    } else if ( strcmp(command, "info") ==0) {
      uint8_t x = finger.getParameters();
      Serial.println(finger.status_reg);
      Serial.println(finger.system_id);
      Serial.println(finger.capacity);
      Serial.println(finger.security_level);
      Serial.println(finger.device_addr);
      Serial.println(finger.baud_rate);
      Serial.println(EEPROM.length());
    } else if (strcmp(command, "help") == 0 ) {
      PrintHelp();
    } else {
      PrintHelp();
    }
  }                                   
}

//-------------------------------------- Setup ------------------------------------------
void setup(void){

  Serial.begin(115200);               // Kommunikation mit PC Statusmeldungen / Debug Ausgaben
  pinMode(TouchSensor, INPUT); 
  pinMode(ProgLED, OUTPUT);
  pinMode(ProgButton, INPUT_PULLUP);
  finger.begin(57600);                // Kommunikation mit Singerabdrucksensor (57600baud ist standart)
  String SensorPassword = ReadPWFromEEPROM(MAX_PASSWORDS);
  finger = Adafruit_Fingerprint(&Serial1,hexToDec(SensorPassword));
  if (finger.verifyPassword()) {
    if (Serial) Serial.println("Starting sensor");
    Keyboard.begin();            // Starte USB HID Tastatur Emulation
  } else {                       // Fingerabdrucksensor antwortet nicht
    if (Serial) Serial.println("Sensor does not answer");
    enterProgmode();                  // Start programming when button is pressed during PON
  } 
  if (!digitalRead(ProgButton)) {
    enterProgmode();                  // Start programming when button is pressed during PON
  }
}

//---------------------------------------- Mainloop ------------------------------------------
void loop(void) { 
    int FingerID = getFingerprintIDez();             // Erkennung starten
    
    if ( FingerID > 0 ) {
      Serial.print("Read fingerID: ");
      Serial.println(FingerID);
      KeyOutput(ReadPWFromEEPROM(FingerID-1));                  // Wenn erkannt, Keybord ausgabe des Strings aus dem Array auf der ID - Position
      while (!(active_low ^ digitalRead(TouchSensor))); // hier Bleiben bis neue Berührung
    }   
}

//-------------------------------- getFingerprintIDez --------------------------------------------
int getFingerprintIDez() {
  uint8_t p = finger.getImage();
  if (p != FINGERPRINT_OK)  return -1;
  finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE); // Fingerabdruck eingelesen
  p = finger.image2Tz();
  finger.LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_PURPLE);
  if (p != FINGERPRINT_OK)  return -1;

  p = finger.fingerSearch();
  if (p != FINGERPRINT_OK) {
    finger.LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_PURPLE); // Fingerabdruck nicht im Datenbank
    finger.LEDcontrol(FINGERPRINT_LED_GRADUAL_OFF, 500, FINGERPRINT_LED_RED);
    return -1;
  }
  
  finger.LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_PURPLE);  // Fingerabdruck im Datenbank gefunden
  finger.LEDcontrol(FINGERPRINT_LED_GRADUAL_OFF, 200, FINGERPRINT_LED_BLUE);
  return finger.fingerID;
}

// ---------------------------------------- HEX String in Integer umwandeln  ---------------------------------------
unsigned int hexToDec(String hexString) {

  unsigned int decValue = 0;
  int nextInt;

  hexString.toUpperCase();
  for (int i = 0; i < hexString.length(); i++) {
    nextInt = int(hexString.charAt(i));
    if (nextInt >= 48 && nextInt <= 57) nextInt = map(nextInt, 48, 57, 0, 9);
    if (nextInt >= 65 && nextInt <= 70) nextInt = map(nextInt, 65, 70, 10, 15);
    if (nextInt >= 97 && nextInt <= 102) nextInt = map(nextInt, 97, 102, 10, 15);
    nextInt = constrain(nextInt, 0, 15);
    decValue = (decValue * 16) + nextInt;
  }
  return decValue;
}

//------------------- Ausgabe des Textes über HID-Keybord und Ausführung der Befehle ---------------------
void KeyOutput(const String str) {
  int pos = str.indexOf('§');     
  while (pos >= 0) {
    if (pos > 0) 
      Keyboard.print(str.substring(0, pos - 1));
    str.remove(0, pos + 1);
    char kode = str.charAt(0);
    pos = str.indexOf(';');
    String Daten = str.substring(1, pos);
    byte z;
    switch (kode) {
      case 'w':
        z = hexToDec(Daten);
        Keyboard.write(z);
        break;
      case 't':
        delay(Daten.toInt());
        break;
      case 'p':
        z = hexToDec(Daten);
        Keyboard.press(z);
        break;
      case 'r':
        z = hexToDec(Daten);
        Keyboard.release(z);
        break;
      case 'a':
        Keyboard.releaseAll();
        break;
    }
    str.remove(0, pos + 1);
    pos = str.indexOf('§');
  }
  if (str.length() > 0)
    Keyboard.print(str);
}

//-------------------------------------------- getFingerprintEntoll ---------------------------------
uint8_t getFingerprintEnroll(uint8_t id) {
  int p = -1;

  Serial.println("Bitte den Finger auf das Sensor auflegen");
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    switch (p) {
           case FINGERPRINT_OK:
           Serial.println("Abbild ehalten");
           break;
           case FINGERPRINT_NOFINGER:
           break;
           case FINGERPRINT_PACKETRECIEVEERR:
           Serial.println("Communication error");
            break;
            case FINGERPRINT_IMAGEFAIL:
            Serial.println("Imaging error");
            break;
            default:
            Serial.println("Unknown error");
            break;
    }       // Ende switch
  }         // Ende Schleife bis Finger eingelesen wird

  p = finger.image2Tz(1);
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Abbildung umgewandelt");
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println("Abbildung undeutlich");
      return p;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      return p;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println("Could not find fingerprint features");
      return p;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println("Could not find fingerprint features");
      return p;
    default:
      Serial.println("Unknown error");
      return p;
  }
  Serial.println("Finger vom Sensor entfernen");
  p = 0;
  while (p != FINGERPRINT_NOFINGER) {
    p = finger.getImage();
  }
  delay(1000);
  Serial.print("ID "); Serial.println(id);
  p = -1;
  Serial.println("Bitte den gleichen Finger auflegen");
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Abbildung erhalten");
      break;
    case FINGERPRINT_NOFINGER:
 //     Serial.print(".");
      break;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      break;
    case FINGERPRINT_IMAGEFAIL:
      Serial.println("Imaging error");
      break;
    default:
      Serial.println("Unknown error");
      break;
    }
  }

  // OK success!
  p = finger.image2Tz(2);
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Abbildung umgewandelt");
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println("Image too messy");
      return p;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      return p;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println("Could not find fingerprint features");
      return p;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println("Could not find fingerprint features");
      return p;
    default:
      Serial.println("Unknown error");
      return p;
  }

  // OK converted!
  Serial.print("Erzeuge Modell für #");  Serial.println(id);

  p = finger.createModel();
  if (p == FINGERPRINT_OK) {
    Serial.println("Fingerabdruck Model erstellt!");
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
    return p;
  } else if (p == FINGERPRINT_ENROLLMISMATCH) {
    Serial.println("Fingerabdrücke stimmten nicht überein");
    return p;
  } else {
    Serial.println("Unknown error");
    return p;
  }

  Serial.print("ID: ");
  Serial.println(id);
  p = finger.storeModel(id);
  if (p == FINGERPRINT_OK) {
    Serial.println("Gespeichert!");
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
    return p;
  } else if (p == FINGERPRINT_BADLOCATION) {
    Serial.println("Could not store in that location");
    return p;
  } else if (p == FINGERPRINT_FLASHERR) {
    Serial.println("Error writing to flash");
    return p;
  } else {
    Serial.println("Unknown error");
    return p;
  }
  return true;
}

//------------------------------- deleteFingerprint --------------------------------------------
uint8_t deleteFingerprint(uint8_t id) {
  uint8_t p = -1;

  p = finger.deleteModel(id);
  if (p == FINGERPRINT_OK) {
    Serial.println("Gelöscht!");
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
    return p;
  } else if (p == FINGERPRINT_BADLOCATION) {
    Serial.println("Falsche ID");
    return p;
  } else if (p == FINGERPRINT_FLASHERR) {
    Serial.println("Error writing to flash");
    return p;
  } else {
    Serial.print("Unknown error: 0x"); Serial.println(p, HEX);
    return p;
  }
}

