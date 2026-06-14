// Fingerabdruck Passwort Eingabe über USB HID Keyboard Emulator
// fingerprint usb hid keyboard
// USB Macro Keypad
// shortcuts key fingerprint
// https://esp8266-server.de/fingerprint.html
// Arduino Leonardo Micro + FPC1021A fingerprint ID809

#include <stdint.h>
#include <Adafruit_Fingerprint.h>
#include "KeyboardDE.h"           // Speziel für Deutsche Tastaturbelegung
#include <EEPROM.h>
#include <Crypto.h>
#include <AES.h>
#include <string.h>
#include "key.h"
//#include <Hash.h>
//#include <SHA256.h>

#define TouchSensor 2             // Pin für Fingererkennung
#define ProgLED     3             // Programming Mode Indicator LED
#define ProgButton  4             // Button to enter prog mode during power on
#define active_low  1             // 0- FPC1021A, 1- R503
#define PW_SIZE     32
#define MAX_MESSAGE 40            // max length of command line
#define MAX_PASSWORDS 10          // max number of of passwords the system can hold
#define BLOCKSIZE  16             // AES Blocksize, always 16

Adafruit_Fingerprint finger   = Adafruit_Fingerprint(&Serial1,0x00000000);

AES128 aes128;


//------------------------------------- ReadPWFromEEPROM ----------------------------------
/*
void ReadPWFromEEPROM(uint8_t index, char *buffer){
  uint8_t i = 0;

  buffer[0]=' ';
  while (1){
    buffer[i] = EEPROM.read((PW_SIZE*index) + i);
    if ((buffer[i] == 0) || i > (PW_SIZE)) {
      break;
    }
    i++;
  }
  buffer[i] = '\0';
}
*/

void ReadPWFromEEPROMCrypt(uint8_t index,  char *buffer){
  uint8_t i, block = 0;
  uint8_t cryptPW[BLOCKSIZE];
  aes128.setKey(key,16);

  for (block=0; block < 2; block++){
    EEPROM.get((PW_SIZE * index) + (BLOCKSIZE * block), cryptPW);
    aes128.decryptBlock(buffer + (block * BLOCKSIZE), cryptPW);
  }
  buffer[(i-1) + (BLOCKSIZE * block)] = 0;
}
//------------------------------------- WritePWToEEPROM ----------------------------------
/*
void WritePWToEEPROM(uint8_t index, char *PW){
  uint8_t i = 0;

  while ((PW[i] != 0) && (i < PW_SIZE)){
    EEPROM.write((PW_SIZE*index) + i, PW[i]);
    i++;
  }
  EEPROM.write((PW_SIZE*index) + i, '\0');
}
*/
//------------------------------------- WritePWToEEPROMCrypt ----------------------------------
void WritePWToEEPROMCrypt(uint8_t index, char *PW){
  uint8_t i, block = 0;
  uint8_t cryptPW[BLOCKSIZE];
  char clearPW[BLOCKSIZE];
  bool stringEnd = false;

  aes128.setKey(key,16);
  for (block=0; block < 2; block++){
    for (i=0; i<BLOCKSIZE; i++){
      if (PW[i + (BLOCKSIZE * block)] == 0){
        stringEnd = true;
      }
      if (stringEnd) {
        clearPW[i]=0;
      } else {
        clearPW[i] = PW[i + (BLOCKSIZE * block)];
      }
    }
    aes128.encryptBlock(cryptPW, clearPW);
    EEPROM.put((PW_SIZE*index) + (BLOCKSIZE * block), cryptPW);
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
  Serial.println(F("Usage:"));
  Serial.println(F("exit        Exit admin interface"));
  Serial.println(F("info        Get sensor info"));
  Serial.println(F("rfp id      Register fingerprint to id"));
  Serial.println(F("dfp id      Delete fingerprint at id"));
  Serial.println(F("dpw id|all  Delete password"));
  Serial.println(F("rpw         Show all passwords"));
  Serial.println(F("wpw pw id   Enter password at index [1-10]"));
  Serial.println(F("            use §w0xb0; for CR at the end"));
  Serial.println(F("spw pp      Set sensor password (0x00000000"));
}

//-------------------------------------- enterProgmode ----------------------------------------
// Here we programm fingerprints and passwords
void enterProgmode(){
  int result, index_int, i, j;
  char commandBuffer[MAX_MESSAGE];
  char *command, *pw, *index;
  //SHA256 sha256;
  //Hash *hash = &sha256;
  //uint8_t hashChars[PW_SIZE];


  // Wait for serial connection to be established
  // timeout !!!
  while (!Serial){
    digitalWrite(ProgLED,HIGH);
    delay(500);
    digitalWrite(ProgLED,LOW);
    delay(500);
  }
  digitalWrite(ProgLED,HIGH);
  Serial.println(F("Welcome to the fingerfood admin interface."));

/*
  while(memcmp(hashChars, commandBuffer, PW_SIZE) != 0){
    Serial.print("Password: ");
    ReadCommand(commandBuffer);
    hash->reset();
    hash->update(commandBuffer, strlen(commandBuffer));
    hash->finalize(hashChars, sizeof(hashChars));
    ReadPWFromEEPROM2(MAX_PASSWORDS+1, commandBuffer);
  }
  Serial.println("OK");
*/

  while(1){
    commandBuffer[0]=0;
    Serial.print("> ");
    ReadCommand(commandBuffer);
    //Serial.print("you entered ");
    //Serial.println(commandBuffer);
    command = strtok(commandBuffer, " ");
//----------------------------------------------- exit exit admin interface
    if (strcmp(command, "exit") ==0){
      Serial.println(F("Exit admin interface. Bye"));
      digitalWrite(ProgLED, LOW);
      return;
//----------------------------------------------- rpw read all passwords password
    } else if (strcmp(command, "rpw") == 0) {
      Serial.println(F("I F     PW"));
      Serial.println(F("-----------------"));
      for(i=0; i<MAX_PASSWORDS+1; i++){
        Serial.print(i+1);
        Serial.print(" ");
        result = isIndexOccupied(i);
        if (result == 1){
          Serial.print(F("True "));
        } else {
          Serial.print(F("False"));
        }
        Serial.print(" ");
        ReadPWFromEEPROMCrypt(i , commandBuffer);
        Serial.print(commandBuffer);

        /*
        Serial.print("    ");
        j=0;
        while (1){
          if ((commandBuffer[j] == 0) || j > (PW_SIZE)) {
            Serial.print(commandBuffer[j], HEX);
            break;
          }
          Serial.print(commandBuffer[j], HEX);
          Serial.print(" ");
          j++;
        }
        */
        Serial.println();
      }
//----------------------------------------------- wpw add password
    } else if (strcmp(command, "wpw") == 0 ){
      pw = strtok(NULL, " ");
      if((pw == NULL) || strlen(pw) > PW_SIZE - 1) {
        PrintHelp();
        continue;
      }
      index = strtok(NULL, " ");
      if(index == NULL){
        PrintHelp();
        continue;
      }
      index_int = atoi(index);
      if((index_int < 1) || (index_int > MAX_PASSWORDS)){
        PrintHelp();
        continue;
      }
      WritePWToEEPROMCrypt(index_int-1, pw);

//----------------------------------------------- spw set sensor password
    } else if (strcmp(command, "spw") == 0 ){
      pw = strtok(NULL, " ");
      if((pw == NULL) || strlen(pw) > 10){
        PrintHelp();
        continue;
      }
      WritePWToEEPROMCrypt(MAX_PASSWORDS, pw);
      Serial.println("Done");
//----------------------------------------------- rfp register fingerprint
    } else if (strcmp(command, "rfp") == 0 ){
      index = strtok(NULL, " ");
      if(index == NULL){
        PrintHelp();
        continue;
      }
      index_int = atoi(index);
      if((index_int < 0) || (index_int > MAX_PASSWORDS )){
        PrintHelp();
        continue;
      }
      while (!getFingerprintEnroll(index_int-1)){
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
       if((index_int < 0) || (index_int > MAX_PASSWORDS)){
        PrintHelp();
        continue;
      }
      deleteFingerprint(index_int - 1);
//----------------------------------------------- dpw delete password
    } else if ( strcmp(command, "dpw") ==0) {
      index = strtok(NULL, " ");
      if(index == NULL){
        PrintHelp();
        continue;
      }
      if(index == "all"){
        for(i=0; i<MAX_PASSWORDS; i++){
          WritePWToEEPROMCrypt(i, 0);
        }
        continue;
      }
      index_int = atoi(index);
       if((index_int < 0) || (index_int > MAX_PASSWORDS)){
        PrintHelp();
        continue;
      }
      WritePWToEEPROMCrypt(index_int-1, 0);

//----------------------------------------------- apw set admin password
/*
    } else if ( strcmp(command, "apw") ==0) {

        Serial.print("--- apw --");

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
//      }result = finger.getTemplateCount();
      if (result == FINGERPRINT_OK) {
        Serial.println(finger.templateCount);
      } else {
        Serial.print("error ");
        Serial.println(result);
      }
//      Serial.println();
      WritePWToEEPROM(MAX_PASSWORDS+1, hashChars);
  */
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
      result = finger.getTemplateCount();
      if (result == FINGERPRINT_OK) {
        Serial.println(finger.templateCount);
      } else {
        Serial.print(F("error "));
        Serial.println(result);
      }
    } else {
      PrintHelp();
    }
  }
}

//-------------------------------------- Setup ------------------------------------------
void setup(void){
  char sensorPW[PW_SIZE];

  Serial.begin(115200);               // Kommunikation mit PC Statusmeldungen / Debug Ausgaben
  pinMode(TouchSensor, INPUT);
  pinMode(ProgLED, OUTPUT);
  pinMode(ProgButton, INPUT_PULLUP);
  finger.begin(57600);                // Kommunikation mit Singerabdrucksensor (57600baud ist standart)
  ReadPWFromEEPROMCrypt(MAX_PASSWORDS, sensorPW);

  finger = Adafruit_Fingerprint(&Serial1,hexToDec(sensorPW));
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
    int FingerID;
    char pw[PW_SIZE];

    FingerID = getFingerprintIDez();             // Erkennung starten
    if ( FingerID >= 0 ) {
      Serial.print(F("Read fingerID: "));
      Serial.println(FingerID + 1);
      ReadPWFromEEPROMCrypt(FingerID, pw);
      KeyOutput(pw);                  // Wenn erkannt, Keybord ausgabe des Strings aus dem Array auf der ID - Position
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

  Serial.println(F("Please put finger on sensor"));
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    switch (p) {
      case FINGERPRINT_OK:
        Serial.println(F("Finger scanned"));
      break;
      case FINGERPRINT_NOFINGER:
        //Serial.println("No finger");
      break;
      case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println(F("Communication error"));
      break;
      case FINGERPRINT_IMAGEFAIL:
        Serial.println(F("Imaging error"));
      break;
      default:
        Serial.println(F("Unknown error"));
      break;
    }       // Ende switch
  }         // Ende Schleife bis Finger eingelesen wird

  p = finger.image2Tz(1);
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println(F("Image converted"));
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println(F("Image too messy"));
      return p;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println(F("Communication error"));
      return p;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println(F("Could not find fingerprint features"));
      return p;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println(F("Could not find fingerprint features"));
      return p;
    default:
      Serial.println(F("Unknown error"));
      return p;
  }
  Serial.println(F("Plese release finger"));
  p = 0;
  while (p != FINGERPRINT_NOFINGER) {
    p = finger.getImage();
  }
  delay(1000);
  p = -1;
  Serial.println(F("Please put the same finger on sensor"));
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    switch (p) {
    case FINGERPRINT_OK:
      Serial.println(F("Finger scanned"));
      break;
    case FINGERPRINT_NOFINGER:
      //Serial.print("No finger");
      break;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println(F("Communication error"));
      break;
    case FINGERPRINT_IMAGEFAIL:
      Serial.println(F("Imaging error"));
      break;
    default:
      Serial.println(F("Unknown error"));
      break;
    }
  }

  // OK success!
  p = finger.image2Tz(2);
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println(F("Image converted"));
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println(F("Image too messy"));
      return p;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println(F("Communication error"));
      return p;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println(F("Could not find fingerprint features"));
      return p;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println(F("Image fail"));
      return p;
    default:
      Serial.println("Unknown error");
      return p;
  }

  // OK converted!
  Serial.print("Create model for #");  Serial.println(id+1);

  p = finger.createModel();
  if (p == FINGERPRINT_OK) {
    Serial.println("Model created");
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println(F("Communication error"));
    return p;
  } else if (p == FINGERPRINT_ENROLLMISMATCH) {
    Serial.println(F("Scanns do not fit"));
    return p;
  } else {
    Serial.println(F("Unknown error"));
    return p;
  }

  p = finger.storeModel(id);
  if (p == FINGERPRINT_OK) {
    Serial.println(F("Model saved"));
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println(F("Communication error"));
    return p;
  } else if (p == FINGERPRINT_BADLOCATION) {
    Serial.println(F("Could not store in that location"));
    return p;
  } else if (p == FINGERPRINT_FLASHERR) {
    Serial.println(F("Error writing to flash"));
    return p;
  } else {
    Serial.println(F("Unknown error"));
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
    Serial.println(F("Communication error"));
    return p;
  } else if (p == FINGERPRINT_BADLOCATION) {
    Serial.println(F("Wrong ID"));
    return p;
  } else if (p == FINGERPRINT_FLASHERR) {
    Serial.println(F("Error writing to flash"));
    return p;
  } else {
    Serial.print(F("Unknown error: 0x"));
    Serial.println(p, HEX);
    return p;
  }
}

//----------------------------------- downloadFingerprintTem,plate
uint8_t isIndexOccupied(uint16_t id) {
  uint8_t p = finger.loadModel(id);
  switch (p) {
  case FINGERPRINT_OK:
    return 1;
    break;
  case FINGERPRINT_PACKETRECIEVEERR:
    Serial.println(F("Communication error"));
    return p;
    break;
  default:
    return 0;
  }
  return p;
}
