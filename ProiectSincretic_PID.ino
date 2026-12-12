#include <LiquidCrystal.h>

const unit8_t PIN_LCD_RS = 12, PIN_LCD_EN = 1;
const uint8_t PIN_LCD_D4 = 5, PIN_LCD_D5 = 4, PIN_LCD_D6 = 3, PIN_LCD_D7 = 2;
const uint8_t PIN_BTN_OK = 6, PIN_BTN_CANCEL = 7, PIN_BTN_PLUS = 8, PIN_BTN_MINUS = 10;
const uint8_t PIN_HEATER = 9; //PWM (timer1), 220 ohm, baza TIP31C
const uint8_t PIN_LM35 = A0;
const uint8_t PIN_NOISE = A1; //lasat neconectat, sursa de zgomot pt TRNG
const uint8_t PIN_LED = 13; //led de pe placa

LiquidCrystal lcd(PIN_LCD_RS, PIN_LCD_EN, PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7);