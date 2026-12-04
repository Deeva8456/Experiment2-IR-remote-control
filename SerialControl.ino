/**
* @file SerialControl.ino
* @brief Serial commands, calculator input and mode switching.
*/
#include <Arduino.h>
#include <ctype.h>
#include <string.h>
// Start in IR remote mode.
static bool pythonMode = false;
// Serial input buffer.
static char serialLine[80];
static byte serialLength = 0;
static bool serialTooLong = false;
// Check whether Python/Serial mode is active.
bool isPythonMode() {
 return pythonMode;
}
// Switch between IR remote and Python/Serial mode.
void Mode() {
 if (isRemoteLearning()) {
   cancelRemoteLearning();
   Serial.println(F("Remote learning cancelled"));
 }
 pythonMode = !pythonMode;
 clearIREquation();
 if (pythonMode) {
   Serial.println(F("Mode: Python/Serial. Enter 1+2 then Send."));
 }
 else {
   Serial.println(F("Mode: IR remote input"));
 }
}
// Display available commands.
void showHelp() {
 Serial.println(
   F("Commands: Red, Green, Blue, LEDoff, LEDtest, DISPLAYtest, Mode")
 );
 Serial.println(
   F("Remote setup: IRlearn, IRcancel. Other: Help")
 );
 Serial.println(
   F("Reset starts in IR mode. Send Mode for Python/Serial equations.")
 );
 Serial.println(
   F("Equations: 1+2, 100+25=, -10*-2. Each number: -128 to 127.")
 );
}
// Process a completed Serial input line.
static void processSerialLine(const char *line) {
 // Ignore spaces and capitalisation in commands.
 char command[sizeof(serialLine)];
 byte length = 0;
 for (const char *p = line; *p; p++) {
   if (!isspace((unsigned char)*p)) {
     command[length++] = tolower((unsigned char)*p);
   }
 }
 command[length] = '\0';
 if (length == 0) {
   return;
 }
 if (strcmp(command, "red") == 0) {
   Red();
   Serial.println(F("Red LED on"));
 }
 else if (strcmp(command, "green") == 0) {
   Green();
   Serial.println(F("Green LED on"));
 }
 else if (strcmp(command, "blue") == 0) {
   Blue();
   Serial.println(F("Blue LED on"));
 }
 else if (strcmp(command, "ledoff") == 0) {
   LEDoff();
   Serial.println(F("All RGB LEDs off"));
 }
 else if (strcmp(command, "ledtest") == 0) {
   LEDtest();
 }
 else if (strcmp(command, "displaytest") == 0) {
   DISPLAYtest();
 }
 else if (strcmp(command, "mode") == 0) {
   Mode();
 }
 else if (strcmp(command, "help") == 0) {
   showHelp();
 }
 else if (strcmp(command, "irlearn") == 0) {
   pythonMode = false;
   startRemoteLearning();
 }
 else if (strcmp(command, "ircancel") == 0) {
   cancelRemoteLearning();
   Serial.println(
     F("Learning cancelled; previous saved mapping restored if available.")
   );
 }
 else if (isRemoteLearning()) {
   Serial.println(
     F("Finish remote learning or send IRcancel.")
   );
 }
 else if (pythonMode) {
   calculate(line);
 }
 else {
   Serial.println(
     F("IR mode: use the remote, or send Mode for Serial equations.")
   );
 }
}
// Read Serial input without blocking the IR receiver.
void readSerial() {
 while (Serial.available() > 0) {
   char c = Serial.read();
   if (c == '\n' || c == '\r') {
     if (serialTooLong) {
       Serial.println(F("Error: input line too long."));
     }
     else if (serialLength > 0) {
       serialLine[serialLength] = '\0';
       processSerialLine(serialLine);
     }
     serialLength = 0;
     serialTooLong = false;
   }
   else if (!serialTooLong) {
     if (serialLength < sizeof(serialLine) - 1) {
       serialLine[serialLength++] = c;
     }
     else {
       serialTooLong = true;
     }
   }
 }
}