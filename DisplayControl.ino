/**
* @file DisplayControl.ino
* @brief MAX7219 LED matrix control and startup animation.
*/
#include <Arduino.h>
#include <avr/pgmspace.h>
// 24 animation frames supplied for the 8x8 LED matrix.
// PROGMEM saves Arduino Uno RAM.
const uint64_t IMAGES[] PROGMEM = {
 0x0001020505020100,
 0x0102050a0a050201,
 0x02050a14140a0502,
 0x050a142828140a05,
 0x0a1428505028140a,
 0x142850a0a0502814,
 0x000000000018245a,
 0x0000000018245aa5,
 0x00000018245aa542,
 0x000018245aa54281,
 0x0018245aa5428100,
 0x18245aa542810000,
 0x008040a0a0408000,
 0x8040a05050a04080,
 0x40a050282850a040,
 0xa0502814142850a0,
 0x5028140a0a142850,
 0x28140a05050a1428,
 0x5a24180000000000,
 0xa55a241800000000,
 0x42a55a2418000000,
 0x8142a55a24180000,
 0x008142a55a241800,
 0x00008142a55a2418
};
const int IMAGES_LEN = sizeof(IMAGES) / sizeof(IMAGES[0]);
// Send data to the LED matrix.
void matrixWrite(byte address, byte value) {
 digitalWrite(matrixCS, LOW);
 shiftOut(matrixDIN, matrixCLK, MSBFIRST, address);
 shiftOut(matrixDIN, matrixCLK, MSBFIRST, value);
 digitalWrite(matrixCS, HIGH);
}
// Clear the matrix.
void matrixClear() {
 for (byte row = 1; row <= 8; row++) {
   matrixWrite(row, 0x00);
 }
}
// Initialise the MAX7219 display.
void matrixBegin() {
 digitalWrite(matrixCS, HIGH);
 pinMode(matrixCS, OUTPUT);
 pinMode(matrixDIN, OUTPUT);
 pinMode(matrixCLK, OUTPUT);
 digitalWrite(matrixCLK, LOW);
 matrixWrite(0x0F, 0);
 matrixWrite(0x0C, 0);
 matrixWrite(0x09, 0);
 matrixWrite(0x0B, 7);
 matrixWrite(0x0A, 2);
 matrixClear();
 matrixWrite(0x0C, 1);
}
// Display one animation frame.
void displayFrame(int frameIndex) {
    uint64_t image;

    memcpy_P(&image, &IMAGES[frameIndex], sizeof(image));

    for (byte row = 0; row < 8; row++) {
        byte rowData = (byte)(image >> (56 - row * 8));
        matrixWrite(row + 1, rowData);
    }
}
// Display the arrow animation during the display test.
void DISPLAYtest() {

    Serial.println(F("Starting display test"));

    matrixBegin();

    // Illuminate each row individually.
    for (byte row = 1; row <= 8; row++) {
        matrixWrite(row, 255);
        delay(150);
    }

    // Keep all rows illuminated briefly.
    delay(1000);

    // Turn off the matrix.
    matrixClear();

    Serial.println(F("Display test complete"));
}
// Play animation when Arduino starts.
void playSplashAnimation() {
    Serial.println(F("Starting LED matrix animation"));

    for (int i = 0; i < IMAGES_LEN; i++) {
        displayFrame(i);
        delay(120);
    }

    matrixClear();

    Serial.println(F("Startup animation complete"));
}