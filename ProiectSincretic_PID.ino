#include <LiquidCrystal.h>


//Pini
const uint8_t PIN_LCD_RS = 12, PIN_LCD_EN = 11;
const uint8_t PIN_LCD_D4 = 5, PIN_LCD_D5 = 4, PIN_LCD_D6 = 3, PIN_LCD_D7 = 2;
const uint8_t PIN_BTN_OK = 6, PIN_BTN_CANCEL = 7, PIN_BTN_PLUS = 8, PIN_BTN_MINUS = 10;
const uint8_t PIN_HEATER = 9; //PWM (timer1), 220 ohm, baza TIP31C
const uint8_t PIN_LM35 = A0;
const uint8_t PIN_NOISE = A1; //lasat neconectat, sursa de zgomot pt TRNG
const uint8_t PIN_LED = 13; //led de pe placa

LiquidCrystal lcd(PIN_LCD_RS, PIN_LCD_EN, PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7);


//Constante de configurare
const float VREF = 1.100; //referinta interna de 1,1 V (se calibreaza mai tarziu)
const float T_OFFSET = 0.0; //corectie de offset a senzorului, in grade C
const unsigned long TS_MS = 500; //perioada de esantionare
const unsigned long LCD_PERIOD_MS = 250;

//BUTOANE: debounce, detectarea apasarii, auto-repetare pe + si -
enum {B_OK, B_CANCEL, B_PLUS, B_MINUS, B_COUNT};
const uint8_t BTN_PINS[B_COUNT] = {PIN_BTN_OK, PIN_BTN_CANCEL, PIN_BTN_PLUS, PIN_BTN_MINUS};
const unsigned long DEBOUNCE_MS = 30, REPEAT_DELAY_MS = 500, REPEAT_MS = 120;

struct Button
{
    bool raw, pressed; //citirea bruta si starea stabila
    unsigned long tRaw, tNext; //momentul ultimei schimbari si al urmatoarei repetari
    uint8_t reps; //numarul de auto-repetari (pentru accelerare)
};
Button btn[B_COUNT];

uint8_t readButtons(unsigned long now) //intoarce o masca: bitul i = butonul i a fost apasat
{
    uint8_t ev = 0;
    for(uint8_t i=0;i<B_COUNT;i++){
        Button &b = btn[i];
        bool r = digitalRead(BTN_PINS[i]) == LOW; //apasat = LOW (pull-up intern)
        
        if(r != b.raw){
            b.raw = r;
            b.tRaw = now;
        } 
        
        if(now - b.tRaw >=DEBOUNCE_MS && b.pressed != b.raw) //stabil de 30 ms
        {
            b.pressed = b.raw;
            if(b.pressed){
                ev |= 1 << i;
                b.reps = 0;
                b.tNext = now + REPEAT_DELAY_MS;
            }
        }

        if(b.pressed && (i == B_PLUS || i == B_MINUS) && (long)(now - b.tNext) >= 0) //tinut apasat
        {
            ev |= 1 << i;
            if(b.reps < 255)
                b.reps++;
            b.tNext = now + REPEAT_MS;
        }
    }
    return ev;
}

//MASURAREA TEMPERATURII
float adcAvg = 0;
float readTemperature()
{
    uint16_t sum = 0;

    for(uint8_t i=0; i<16; i++)
    {
        sum += analogRead(PIN_LM35); //mediere pe 16 esantioane
    }

    adcAvg = sum/16.0;
    return adcAvg * VREF / 1024.0 * 100.0 + T_OFFSET; //10 mV/grad -> x100
}

//COMANDA BECULUI (PWM pe D9)
float uOut = 0; //comanda becului in procente

void setHeater(float percent)
{
    analogWrite(PIN_HEATER, (uint8_t)(percent * 2.55 + 0.5));
}

//comanda manuala de test
void readSerialCommand()
{
    if(Serial.available())
    {
        float v = Serial.parseFloat();
        while(Serial.available())
        {
            Serial.read(); //golirea restului din linie
        }
        uOut = constrain(v, 0, 100);
    }
}

//INTERFATA UTILIZATOR
const char *const BTN_NAMES[B_COUNT] = {"OK", "Cancel", "+", "-"};
const char *lastBtn = "-"; //test: ultimul buton apasat, afisat pe LCD
float tReal = 0; //temperatura masurata
char lcdCache[2][17];

void lcdLine(uint8_t row, const char *s)
{
    char buf[17];
    uint8_t i = 0;

    for (; i < 16 && s[i]; i++) 
        buf[i] = s[i];

    for (; i < 16; i++) 
        buf[i] = ' ';

    buf[16] = 0;
    if (strcmp(buf, lcdCache[row]) != 0) 
    {
        lcd.setCursor(0, row);
        lcd.print(buf);
        strcpy(lcdCache[row], buf);
    }
}

void fmt(char *out, float v, uint8_t dec)
{
    dtostrf(v, 0, dec, out); //sprintf pe Arduino nu stie %f
}

void drawLcd()
{
    char l1[17], l2[17], a[12];
    fmt(a, tReal, 1);
    sprintf(l1, "T=%s u=%u%%", a, (unsigned)(uOut + 0.5));
    sprintf(l2, "Buton: %s", lastBtn);
    lcdLine(0, l1);
    lcdLine(1, l2);
}

//pasul de control (la fiecare TS)
void controlStep()
{
    tReal = readTemperature();
    setHeater(uOut); //comanda manuala de test, din Serial Monitor

    Serial.print(F("T="));
    Serial.print(tReal, 2);
    Serial.print(F(" u="));
    Serial.println(uOut, 0);
}

//setup si loop
unsigned long lastSample = 0, lastLcd = 0;

void setup()
{
    pinMode(PIN_HEATER, OUTPUT);
    setHeater(0); //becul stins

    for(uint8_t i=0;i<B_COUNT;i++)
        pinMode(BTN_PINS[i], INPUT_PULLUP);

    Serial.begin(115200);
    lcd.begin(16,2);

    analogReference(INTERNAL); //1,1 V -> rezolutie ~0,1 grade
    for (uint8_t i = 0; i < 8; i++)
        analogRead(PIN_LM35); //primele citiri dupa comutare sunt gresite
    delay(10);

    tReal = readTemperature();
    lastSample = millis();
}

void loop()
{
    unsigned long now = millis();
    uint8_t ev = readButtons(now);
    for(uint8_t i=0;i<B_COUNT;i++){
        if(ev & (1 << i))
            lastBtn = BTN_NAMES[i];
    }
    readSerialCommand();

    if(now - lastSample >= TS_MS)
    {
        lastSample += TS_MS;
        controlStep();
    }

    if(now - lastLcd >= LCD_PERIOD_MS)
    {
        lastLcd = now;
        drawLcd();
    }
}