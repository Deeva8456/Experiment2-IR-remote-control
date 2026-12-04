#include <Arduino.h>
#include <ctype.h>
// Skip spaces in the equation.
static void skipSpaces(const char *&p) {
 while (isspace((unsigned char)*p)) {
   p++;
 }
}
// Read and validate an integer.
static bool readOperand(const char *&p, long &value) {
 skipSpaces(p);
 bool negative = false;
 if (*p == '-' || *p == '+') {
   negative = (*p == '-');
   p++;
 }
 if (*p < '0' || *p > '9') return false;
 value = 0;
 while (*p >= '0' && *p <= '9') {
   value = value * 10 + (*p++ - '0');
   if (value > 128) return false;
 }
 if (negative) value = -value;
 return value >= -128 && value <= 127;
}
// Calculate the result.
void calculate(const char *equation) {
 const char *p = equation;
 long left, right;
 if (!readOperand(p, left)) {
   Serial.println(F("Error: first number must be an integer from -128 to 127."));
   return;
 }
 skipSpaces(p);
 char operation = *p;
 if (operation != '+' && operation != '-' &&
     operation != '*' && operation != '/') {
   Serial.println(F("Error: use +, -, * or /. Example: 1+2"));
   return;
 }
 p++;
 if (!readOperand(p, right)) {
   Serial.println(F("Error: second number must be an integer from -128 to 127."));
   return;
 }
 skipSpaces(p);
 if (*p == '=') {
   p++;
   skipSpaces(p);
 }
 if (*p != '\0') {
   Serial.println(F("Error: enter only two numbers and one operator."));
   return;
 }
 switch (operation) {
   case '+':
     Serial.println(left + right);
     break;
   case '-':
     Serial.println(left - right);
     break;
   case '*':
     Serial.println(left * right);
     break;
   case '/':
     if (right == 0) {
       Serial.println(F("Error: cannot divide by zero."));
     } else {
       Serial.println((double)left / right, 4);
     }
     break;
 }
}