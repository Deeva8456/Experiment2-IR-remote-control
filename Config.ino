#include <Arduino.h>
// RGB LED pins
const byte redPin = 3;
const byte greenPin = 4;
const byte bluePin = 5;
// MAX7219 matrix pins
const byte matrixDIN = 11;
const byte matrixCS = 10;
const byte matrixCLK = 13;
// IR receiver pin
const byte IR_RECEIVE_PIN = 2;
// Serial Monitor baud rate
const unsigned long SERIAL_BAUD_RATE = 9600;