# Tema proiect sincretic sem. 1

Se va realiza un sistem de conducere pe bază de microcontroller care va efectua următoarele funcţii:

- Încălzirea sistemului până la o temperatura setată T_SET într-un timp t_incalzire
- Menţinerea acestei temperaturi pentru o perioada de timp t_mentinere
- Răcirea sistemului treptat într-o perioadă de timp t_racire

## Interfaţa cu utilizatorul

- Sistemul va dispune de un LCD 16x2 pe care va fi afişat meniul, iar în timpul rulării se vor afişa temperatura setată, temperatura curentă şi timpul rămas din etapa actuală (t_incalzire, t_mentinere, t_racire).
- Meniul sistemului va permite modificarea următorilor parametri: T_SET, t_incalzire, t_mentinere, t_racire, K_P, K_I, K_D
- Parametrii vor fi salvaţi în memoria nevolatilă. Repornirea sistemului nu va afecta parametrii salvaţi.
- Navigarea prin meniul echipamentului se va face prin patru butoane: "OK", "Cancel", "+", "-".
- Opţional, se poate crea o interfaţă pe PC pentru afişarea unui grafic al temperaturii.

## Reglarea temperaturii

- Controlul temperaturii va fi asigurat de un regulator de tip PID
- Senzorul de temperatură folosit va fi unul de tip LM35 sau echivalent.
- Elementul de execuţie al sistemului ce va asigura încălzirea senzorului va fi un bec incandescent c.c. de putere >= 5W ce va putea ajunge la o temperatura de minim 50°C
- Se va folosi un releu sau un tranzistor pentru a comanda pornirea/oprirea alimentării acestui bec de către microcontroller.

## Perturbaţii

- Se va implementa un generator de numere random (PRNG sau TRNG)
- Sistemul va dispune de un generator de perturbații care va afecta circuitul de masurare a temperaturii cu valori aleatorii folosind modulul PRNG/TRNG implementat anterior.
- Apăsarea butonului "OK" în timpul rulării unui program de reglare a temperaturii va porni modulul de perturbaţii, iar apăsarea din nou a aceluiaşi buton o va opri.