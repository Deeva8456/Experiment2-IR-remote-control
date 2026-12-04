/**
* @file IRControl.ino
* @brief IR remote calculator, button learning and EEPROM storage.
*/
#include <Arduino.h>
#include <IRremote.hpp>
#include <EEPROM.h>
// IR equation input
static char irEquation[32];
static byte irLength = 0;
// Remote button information
struct RemoteKey {
 uint16_t address;
 uint16_t command;
 uint8_t protocol;
};
// N = negative sign, C = clear.
// The remaining symbols represent calculator operations.
static const char keyCharacters[] = "0123456789NC+-*/=";
static const byte KEY_COUNT = sizeof(keyCharacters) - 1;
static RemoteKey remoteKeys[KEY_COUNT];
// New version so old button assignments are not misinterpreted.
static const uint32_t MAP_MAGIC = 0x49523201UL;
static bool remoteConfigured = false;
static bool learning = false;
static byte learningIndex = 0;
// Clear the current equation
void clearIREquation() {
 irLength = 0;
 irEquation[0] = '\0';
}
// Load previously saved remote buttons
static void loadRemoteMap() {
 uint32_t savedMagic;
 EEPROM.get(0, savedMagic);
 remoteConfigured = (savedMagic == MAP_MAGIC);
 if (remoteConfigured) {
   EEPROM.get(sizeof(savedMagic), remoteKeys);
 }
}
// Save remote buttons
static void saveRemoteMap() {
 uint32_t invalid = 0;
 EEPROM.put(0, invalid);
 EEPROM.put(sizeof(invalid), remoteKeys);
 EEPROM.put(0, MAP_MAGIC);
 remoteConfigured = true;
}
// Tell the user which physical button to press
static void promptRemoteKey() {
 Serial.print(F("Press and release: "));
 if (learningIndex < 10) {
   Serial.println(keyCharacters[learningIndex]);
   return;
 }
 switch (learningIndex) {
   case 10:
     Serial.println(F("* (negative sign)"));
     break;
   case 11:
     Serial.println(F("# (clear)"));
     break;
   case 12:
     Serial.println(F("UP arrow (+)"));
     break;
   case 13:
     Serial.println(F("DOWN arrow (-)"));
     break;
   case 14:
     Serial.println(F("LEFT arrow (*)"));
     break;
   case 15:
     Serial.println(F("RIGHT arrow (/)"));
     break;
   case 16:
     Serial.println(F("OK (equals)"));
     break;
 }
}
// Start the IR receiver
void irBegin() {
 IrReceiver.begin(IR_RECEIVE_PIN, false);
 loadRemoteMap();
 clearIREquation();
}
// Check remote configuration
bool isRemoteConfigured() {
 return remoteConfigured;
}
// Check learning mode
bool isRemoteLearning() {
 return learning;
}
// Begin assigning remote buttons
void startRemoteLearning() {
 clearIREquation();
 learning = true;
 learningIndex = 0;
 remoteConfigured = false;
 Serial.println(F("Remote button learning started."));
 Serial.println(F("Assign the 17 buttons following your remote layout."));
 promptRemoteKey();
}
// Cancel learning
void cancelRemoteLearning() {
 learning = false;
 loadRemoteMap();
}
// Read IR remote input
void readIR() {
 if (!IrReceiver.decode()) {
   return;
 }
 uint8_t protocol =
   (uint8_t)IrReceiver.decodedIRData.protocol;
 uint16_t address =
   IrReceiver.decodedIRData.address;
 uint16_t command =
   IrReceiver.decodedIRData.command;
 bool repeated =
   IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
 IrReceiver.resume();
 if (repeated) {
   return;
 }
 if (protocol == (uint8_t)UNKNOWN) {
   Serial.println(F("IR signal not decoded. Try again."));
   return;
 }
 // Learn each physical remote button
 if (learning) {
   for (byte i = 0; i < learningIndex; i++) {
     if (remoteKeys[i].protocol == protocol &&
         remoteKeys[i].address == address &&
         remoteKeys[i].command == command) {
       Serial.println(F("Button already assigned. Try another."));
       promptRemoteKey();
       return;
     }
   }
   remoteKeys[learningIndex].protocol = protocol;
   remoteKeys[learningIndex].address = address;
   remoteKeys[learningIndex].command = command;
   learningIndex++;
   if (learningIndex == KEY_COUNT) {
     saveRemoteMap();
     learning = false;
     Serial.println(F("Remote mapping saved."));
     Serial.println(F("Enter an equation and press OK."));
   }
   else {
     promptRemoteKey();
   }
   return;
 }
 if (!remoteConfigured) {
   if (!isPythonMode()) {
     Serial.println(F("Send IRlearn to configure the remote."));
   }
   return;
 }
 // Identify the pressed button
 char key = '\0';
 for (byte i = 0; i < KEY_COUNT; i++) {
   if (remoteKeys[i].protocol == protocol &&
       remoteKeys[i].address == address &&
       remoteKeys[i].command == command) {
     key = keyCharacters[i];
     break;
   }
 }
 if (key == '\0') {
   return;
 }
 // Ignore remote equation input during Python/Serial mode
 if (isPythonMode()) {
   return;
 }
 // Clear equation using #
 if (key == 'C') {
   clearIREquation();
   Serial.println(F("Equation cleared"));
   return;
 }
 // Calculate equation using OK
 if (key == '=') {
   if (irLength > 0) {
     calculate(irEquation);
   }
   else {
     Serial.println(F("Enter an equation first."));
   }
   clearIREquation();
   return;
 }
 // The physical * button enters a negative sign.
 // DOWN arrow enters subtraction.
 if (key == 'N') {
   key = '-';
 }
 // Add the selected character to the equation
 if (irLength < sizeof(irEquation) - 1) {
   irEquation[irLength++] = key;
   irEquation[irLength] = '\0';
   Serial.print(F("IR input: "));
   Serial.println(irEquation);
 }
 else {
   clearIREquation();
   Serial.println(F("Error: equation too long. Start again."));
 }
}