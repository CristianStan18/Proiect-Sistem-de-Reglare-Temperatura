# Proiect Sincretic – Sistem de reglare a temperaturii cu PID

Proiect pentru disciplina Proiect Sincretic, semestrul 1, 2026.

## Tema

Un sistem cu microcontroller care:

- încălzește un senzor de temperatură până la o temperatură setată (Tset) într-un timp dat;
- menține temperatura pe o durată dată;
- răcește treptat sistemul într-un timp dat;
- afișează pe un LCD 16×2 temperatura setată, temperatura curentă și timpul rămas din etapă;
- permite modificarea parametrilor (Tset, timpii, Kp, Ki, Kd) dintr-un meniu cu 4 butoane, cu salvare în EEPROM;
- folosește un regulator PID;
- are un generator de perturbații pe măsurarea temperaturii, bazat pe un generator de numere aleatoare.

## Hardware

- Arduino Uno (ATmega328P)
- LCD 16×2 (HD44780) + 4 butoane: OK, Cancel, +, −
- senzor de temperatură LM35
- tranzistor TIP31C + bec 12 V / 5 W, alimentator 12 V

## Stare

În lucru.
