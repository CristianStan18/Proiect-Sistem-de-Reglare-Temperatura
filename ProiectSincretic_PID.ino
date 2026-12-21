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

//tipurile folosite in semnaturi de functii stau aici, sus:
//Arduino IDE genereaza automat prototipurile inaintea primei functii din fisier
enum UiState {UI_MENU, UI_EDIT, UI_RUN, UI_DONE, UI_ERROR}; //starile interfetei


//Constante de configurare
const float VREF = 1.100; //referinta interna de 1,1 V (se calibreaza mai tarziu)
const float T_OFFSET = 0.0; //corectie de offset a senzorului, in grade C
const unsigned long TS_MS = 500; //perioada de esantionare
const unsigned long LCD_PERIOD_MS = 250;

//PARAMETRI EDITABILI
enum {P_TSET, P_TINC, P_TMEN, P_TRAC, P_KP, P_KI, P_KD, P_COUNT};

struct ParamInfo
{
    const char *name;
    float minV, maxV, step;
    uint8_t decimals;
    const char *unit;
    float def;
};

const ParamInfo PINFO[P_COUNT] =
{
    //nume           min     max    pas  zec  unit  implicit
    {"Tset",        25.0,   90.0,  0.5,  1, "C",   50.0},
    {"t incalzire",  0.0, 3600.0,  5.0,  0, "s",  180.0},
    {"t mentinere",  0.0, 3600.0,  5.0,  0, "s",  180.0},
    {"t racire",     0.0, 3600.0,  5.0,  0, "s",  300.0},
    {"Kp",           0.0,  100.0,  0.1,  1, "",     8.0},
    {"Ki",           0.0,   10.0, 0.01,  2, "",    0.08},
    {"Kd",           0.0,  500.0,  0.5,  1, "",    20.0},
};

float par[P_COUNT]; //valorile curente ale parametrilor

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
UiState ui = UI_MENU;
const uint8_t MENU_ITEMS = P_COUNT + 1; //0 = Start, 1..7 = parametrii
uint8_t menuIdx = 0;
float editVal = 0; //valoarea parametrului in timpul editarii

float tReal = 0; //temperatura masurata

//mesaj temporar pe LCD
char msg1[17], msg2[17];
unsigned long msgUntil = 0;

void showMessage(const char *a, const char *b, unsigned long ms)
{
    strncpy(msg1, a, 16);
    msg1[16] = 0;
    strncpy(msg2, b, 16);
    msg2[16] = 0;
    msgUntil = millis() + ms;
}

void handleButtons(uint8_t ev)
{
    if(!ev)
        return;

    bool ok = ev & (1 << B_OK), cancel = ev & (1 << B_CANCEL);
    bool plus = ev & (1 << B_PLUS), minus = ev & (1 << B_MINUS);

    switch(ui)
    {
        case UI_MENU:
            if(plus)
                menuIdx = (menuIdx + 1) % MENU_ITEMS; //urmatorul, cu revenire la inceput
            if(minus)
                menuIdx = (menuIdx + MENU_ITEMS - 1) % MENU_ITEMS; //anteriorul
            if(cancel)
                menuIdx = 0; //inapoi la Start
            if(ok){
                if(menuIdx == 0)
                    showMessage("Start:", "neimplementat", 800);
                else{
                    editVal = par[menuIdx - 1]; //pornesc de la valoarea curenta
                    ui = UI_EDIT;
                }
            }
            break;
        
        case UI_EDIT:
        {
            const ParamInfo &pi = PINFO[menuIdx - 1];
            if(plus || minus){
                uint8_t reps = plus ? btn[B_PLUS].reps : btn[B_MINUS].reps;
                float step = pi.step * (reps > 10 ? 10 : 1); //tinut apasat -> pas x10
                editVal += plus ? step : -step;
                editVal = round(editVal / pi.step) * pi.step; //fara erori de rotunjire acumulate
                editVal = constrain(editVal, pi.minV, pi.maxV);
            }
            if(ok){
                par[menuIdx - 1] = editVal; //salvez valoarea noua
                ui = UI_MENU;
                showMessage("Valoare", "setata", 800);
            }
            if(cancel){
                ui = UI_MENU; //renunt, par[] ramane neschimbat
                showMessage("Modificare", "anulata", 800);
            }
            break;
        }

        default:
            break;
    }
}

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

void formatParam(char *out, uint8_t i, float v) //valoare + unitate, ex. "50.0 C"
{
    char num[10];
    fmt(num, v, PINFO[i].decimals);
    if(PINFO[i].unit[0])
        sprintf(out, "%s %s", num, PINFO[i].unit);
    else
        strcpy(out, num);
}

void drawLcd(unsigned long now)
{
    char l1[40], l2[40], a[12], b[12];

    if((long)(msgUntil - now) > 0) //se afiseaza un mesaj temporar
    {
        lcdLine(0, msg1);
        lcdLine(1, msg2);
        return;
    }

    switch(ui)
    {
        case UI_MENU:
            fmt(b, tReal, 1);
            sprintf(a, "%u/%u", menuIdx + 1, MENU_ITEMS);
            if(menuIdx == 0)
            {
                sprintf(l1, "%-12s%4s", "Start", a);
                sprintf(l2, "%-9sT%s", "OK=start", b);
            }
            else
            {
                char val[12];
                formatParam(val, menuIdx - 1, par[menuIdx - 1]);
                sprintf(l1, "%-12s%4s", PINFO[menuIdx - 1].name, a);
                sprintf(l2, "%-9sT%s", val, b);
            }
            break;

        case UI_EDIT:
        {
            char val[12];
            formatParam(val, menuIdx - 1, editVal);
            sprintf(l1, "%-12s%s", PINFO[menuIdx - 1].name, "EDIT");
            sprintf(l2, "< %s >", val);
            break;
        }

        default:
            l1[0] = l2[0] = 0;
            break;
    }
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

    for(uint8_t i = 0; i < P_COUNT; i++)
        par[i] = PINFO[i].def; //deocamdata doar valorile implicite

    tReal = readTemperature();
    showMessage("Regulator PID", "", 1500);
    lastSample = millis();
}

void loop()
{
    unsigned long now = millis();

    handleButtons(readButtons(now));
    readSerialCommand();

    if(now - lastSample >= TS_MS)
    {
        lastSample += TS_MS;
        controlStep();
    }

    if(now - lastLcd >= LCD_PERIOD_MS)
    {
        lastLcd = now;
        drawLcd(now);
    }
}