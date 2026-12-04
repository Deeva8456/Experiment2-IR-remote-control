#include <Arduino.h>
void playSplashAnimation();
void DISPLAYtest();
void setup() {
 Serial.begin(9600);
 ledBegin();
  matrixBegin();
   irBegin();
 playSplashAnimation();
 showHelp();
 Serial.println(F("Current mode: IR remote input"));
 if (!isRemoteConfigured()) {
   Serial.println(F("Remote buttons not assigned yet. Send IRlearn when ready."));
 }
}
void loop() {
 readSerial();
 readIR();
}