/**
* @file LEDControl.ino
* @brief RGB LED control and colour testing.
*/
#include <Arduino.h>
// Initialise the RGB LED pins.
void ledBegin() {
 LEDoff();
 pinMode(redPin, OUTPUT);
 pinMode(greenPin, OUTPUT);
 pinMode(bluePin, OUTPUT);
}
// Turn all LEDs off.
void LEDoff() {
 // Common-anode RGB LED: HIGH = off, LOW = on.
 digitalWrite(redPin, HIGH);
 digitalWrite(greenPin, HIGH);
 digitalWrite(bluePin, HIGH);
}
// Turn on the red LED.
void Red() {
 LEDoff();
 digitalWrite(redPin, LOW);
}
// Turn on the green LED.
void Green() {
 LEDoff();
 digitalWrite(greenPin, LOW);
}
// Turn on the blue LED.
void Blue() {
 LEDoff();
 digitalWrite(bluePin, LOW);
}
// Test all three LED colours.
void LEDtest() {
 Red();
 delay(500);
 Green();
 delay(500);
 Blue();
 delay(500);
 LEDoff();
 Serial.println(F("LED test complete"));
}