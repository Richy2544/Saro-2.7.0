# Libreria SARO v2.7.0

Libreria per Arduino UNO con comandi globali senza prefisso `saro.`.

## Esempi inclusi

1. `1_TestRuote` — avanti, indietro, destra, sinistra, ferma.
2. `2_TestBraccio` — su, giu, fermaBraccio e calibrazione impulsi servo.
3. `3_TestPinza` — apriPinza, chiudiPinza, lascia/prendi e fermaPinza.
4. `4_TestCompleto` — sequenza dei comandi tradizionali.
5. `5_TestLettere` — disegna una lettera con `letteraL()`.
6. `6_TestScriviParola` — scrive una parola con `scrivi("CIAO")`.
7. `7_TestCalibrazioneScrittura` — imposta i parametri della scrittura e prova una lettera.

## Installazione

1. Chiudi Arduino IDE.
2. Fai una copia di sicurezza della cartella `Saro` attualmente installata.
3. Rimuovi o rinomina la vecchia cartella `Saro` in `Documenti/Arduino/libraries`.
4. Installa questo ZIP da **Sketch > Include Library > Add .ZIP Library**.
5. Riapri Arduino IDE.

Non lasciare due cartelle di libreria chiamate `Saro` in percorsi diversi, per evitare che Arduino selezioni una copia non aggiornata.

## Prima delle prove di scrittura

- Fai le prove su un foglio grande e con il robot sollevato o la penna non a contatto per verificare prima i movimenti.
- Per la scrittura, il robot deve partire all'inizio della riga, rivolto verso l'alto della pagina.
- `giu(1)` abbassa il braccio prima di `inizioScrittura()`.
- Le lettere sono disegnate con un tratto continuo: la penna non viene sollevata tra i segmenti.
- I parametri di calibrazione dipendono da ruote, superficie, batteria e robot. Parti con tempi prudenti e regola gradualmente.

## Hardware

- Ruote: D2, D4, D5, D6.
- Pinza: D9 e D10.
- Servo continuo del braccio: D3.
- Usare un'alimentazione adeguata per motori e servo e collegare le masse GND in comune.
- Con Servo attivo su Arduino UNO, non usare `analogWrite()` su D9/D10.
