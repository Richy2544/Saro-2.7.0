/*
  Saro.cpp - Implementazione SARO v2.7.0
  v2.7.0: aggiunta la scrittura di lettere (letteraA() ... letteraZ(), scrivi()).
*/
#define SARO_CPP_INTERNAL
#include "Saro.h"
#include <Arduino.h>
#include <math.h>
#include <limits.h>

#if defined(__AVR__)
  #include <avr/pgmspace.h>
#else
  #ifndef PROGMEM
    #define PROGMEM
  #endif
  #ifndef pgm_read_byte
    #define pgm_read_byte(a) (*(const uint8_t*)(a))
  #endif
#endif

Saro saro;

Saro::Saro()
  : _inizializzato(false),
    _usStop(SARO_SERVO_STOP),
    _usSu(SARO_SERVO_SU),
    _usGiu(SARO_SERVO_GIU) {}

void Saro::_attendi(float secondi) {
  // Ignora tempi nulli, negativi, NaN e infiniti.
  if (!isfinite(secondi) || secondi <= 0.0f) return;

  double ms = (double)secondi * 1000.0;
  if (ms > (double)ULONG_MAX) ms = (double)ULONG_MAX;
  delay((unsigned long)(ms + 0.5));
}

void Saro::_assicuraInizio() {
  if (!_inizializzato) avvia();
}

void Saro::avvia() {
  if (_inizializzato) return;

  pinMode(SARO_PIN_IN1, OUTPUT);
  pinMode(SARO_PIN_IN2, OUTPUT);
  pinMode(SARO_PIN_IN3, OUTPUT);
  pinMode(SARO_PIN_IN4, OUTPUT);
  pinMode(SARO_PIN_PINZA_IN3, OUTPUT);
  pinMode(SARO_PIN_PINZA_IN4, OUTPUT);

  // Imposta subito tutte le uscite motore a LOW.
  digitalWrite(SARO_PIN_IN1, LOW);
  digitalWrite(SARO_PIN_IN2, LOW);
  digitalWrite(SARO_PIN_IN3, LOW);
  digitalWrite(SARO_PIN_IN4, LOW);
  digitalWrite(SARO_PIN_PINZA_IN3, LOW);
  digitalWrite(SARO_PIN_PINZA_IN4, LOW);

  // Imposta prima il flag: evita richiami ricorsivi durante l'avvio.
  _inizializzato = true;

  // Servo.h usa Timer1 su UNO. D9/D10 sono usati solo come uscite digitali:
  // NON usare analogWrite() su D9/D10 mentre Servo è attivo.
  _servo.attach(SARO_PIN_SERVO, 500, 2500);
  _servo.writeMicroseconds(_usStop);
  delay(300); // lascia stabilizzare il servo continuo sul neutro
}

void Saro::_motore(uint8_t pinA, uint8_t pinB, int dir, bool inverti) {
  if (inverti) dir = -dir;

  // Prima porta entrambi gli ingressi a LOW, poi imposta la direzione.
  digitalWrite(pinA, LOW);
  digitalWrite(pinB, LOW);

  if (dir > 0) {
    digitalWrite(pinA, HIGH);
  } else if (dir < 0) {
    digitalWrite(pinB, HIGH);
  }
}

void Saro::_ruote(int dirSx, int dirDx, float secondi) {
  _assicuraInizio();
  _motore(SARO_PIN_IN1, SARO_PIN_IN2, dirSx, SARO_INVERTI_SINISTRA);
  _motore(SARO_PIN_IN3, SARO_PIN_IN4, dirDx, SARO_INVERTI_DESTRA);
  _attendi(secondi);
  ferma();
}

void Saro::avanti(float s)   { _ruote(+1, +1, s); }
void Saro::indietro(float s) { _ruote(-1, -1, s); }
void Saro::destra(float s)   { _ruote(+1, -1, s); }
void Saro::sinistra(float s) { _ruote(-1, +1, s); }
void Saro::passo(float s)    { _ruote(+1, +1, s); }

void Saro::ferma() {
  _assicuraInizio();
  digitalWrite(SARO_PIN_IN1, LOW);
  digitalWrite(SARO_PIN_IN2, LOW);
  digitalWrite(SARO_PIN_IN3, LOW);
  digitalWrite(SARO_PIN_IN4, LOW);
}

void Saro::_comandaPinza(bool apri) {
  // Stop elettrico prima di cambiare direzione (L298N).
  digitalWrite(SARO_PIN_PINZA_IN3, LOW);
  digitalWrite(SARO_PIN_PINZA_IN4, LOW);
  delay(SARO_PINZA_TEMPO_INVERSIONE_MS);

  const bool in3High = apri
    ? (SARO_PINZA_APRE_IN3_HIGH != 0)
    : (SARO_PINZA_APRE_IN3_HIGH == 0);

  digitalWrite(SARO_PIN_PINZA_IN3, in3High ? HIGH : LOW);
  digitalWrite(SARO_PIN_PINZA_IN4, in3High ? LOW : HIGH);
}

void Saro::apriPinza(float s) {
  _assicuraInizio();
  if (!isfinite(s) || s <= 0.0f) { fermaPinza(); return; }
  _comandaPinza(true);
  _attendi(s);
  fermaPinza();
}

void Saro::chiudiPinza(float s) {
  _assicuraInizio();
  if (!isfinite(s) || s <= 0.0f) { fermaPinza(); return; }
  _comandaPinza(false);
  _attendi(s);
  fermaPinza();
}

void Saro::lascia(float s) { apriPinza(s); }
void Saro::prendi(float s) { chiudiPinza(s); }

void Saro::fermaPinza() {
  _assicuraInizio();
  digitalWrite(SARO_PIN_PINZA_IN3, LOW);
  digitalWrite(SARO_PIN_PINZA_IN4, LOW);
}

void Saro::_muoviBraccio(int impulso, float secondi) {
  _assicuraInizio();

  if (!isfinite(secondi) || secondi <= 0.0f) {
    fermaBraccio();
    return;
  }

  if (!_servo.attached()) {
    _servo.attach(SARO_PIN_SERVO, 500, 2500);
    _servo.writeMicroseconds(_usStop);
    delay(250); // stabilizza il neutro prima di impartire il movimento
  }

  _servo.writeMicroseconds(impulso);
  _attendi(secondi);
  fermaBraccio();
}

void Saro::su(float s) { _muoviBraccio(_usSu, s); }
void Saro::giu(float s) { _muoviBraccio(_usGiu, s); }

void Saro::fermaBraccio() {
  _assicuraInizio();
  if (_servo.attached()) {
    _servo.writeMicroseconds(_usStop);
    delay(100);
  }
}

void Saro::aspetta(float s) {
  _assicuraInizio();
  _attendi(s);
}

void Saro::fermaTutto() {
  _assicuraInizio();
  ferma();
  fermaPinza();
  fermaBraccio();
}

bool Saro::impostaImpulsiServo(int stopUs, int suUs, int giuUs) {
  if (stopUs < 500 || stopUs > 2500 ||
      suUs < 500 || suUs > 2500 ||
      giuUs < 500 || giuUs > 2500 ||
      suUs == giuUs || stopUs == suUs || stopUs == giuUs) {
    return false;
  }

  _usStop = stopUs;
  _usSu = suUs;
  _usGiu = giuUs;

  if (_servo.attached()) {
    _servo.writeMicroseconds(_usStop);
    delay(100);
  }
  return true;
}

/* ======================================================================
   SCRITTURA DI LETTERE (novità v2.7.0)

   Come funziona:
   - Ogni lettera è un percorso di punti su una griglia larga 4 e alta 6
     (origine in basso a sinistra). La penna resta SEMPRE abbassata:
     il robot non alza mai la matita, quindi ogni lettera è disegnata
     con un solo tratto continuo (i tratti si ripassano dove serve).
   - Per andare da un punto al successivo il robot ruota sul posto
     (destra()/sinistra()) e poi va avanti(). Non usa mai su()/giu():
     il braccio non viene toccato dalla scrittura.
   - Ogni lettera parte e finisce sulla riga di base. Alla fine il robot
     si porta davanti alla lettera successiva e si rimette dritto.
   - Come penna: all'inizio si abbassa il braccio una volta sola con giu().

   Posizione di partenza: matita in contatto col foglio, robot rivolto
   verso l'alto della pagina, all'inizio della riga.
   ====================================================================== */

// ---- Calibrazione (si può cambiare con impostaCalibrazioneScrittura) ----
#ifndef SARO_SCRITTURA_UNITA_CM
#define SARO_SCRITTURA_UNITA_CM 1.0f      // lato di un quadretto della griglia, in cm
#endif
#ifndef SARO_SCRITTURA_SEC_PER_CM
#define SARO_SCRITTURA_SEC_PER_CM 0.10f   // secondi di avanti() per percorrere 1 cm
#endif
#ifndef SARO_SCRITTURA_SEC_PER_GRADO
#define SARO_SCRITTURA_SEC_PER_GRADO 0.010f // secondi di rotazione per 1 grado
#endif
#ifndef SARO_SCRITTURA_PAUSA_S
#define SARO_SCRITTURA_PAUSA_S 0.15f      // pausa tra un movimento e l'altro
#endif

#define SARO_LETTERA_AVANZAMENTO 5.0f     // 4 di larghezza + 1 di spazio
#define SARO_SPAZIO_PAROLE 3.0f

// Stato della scrittura (in unità di griglia e gradi).
static float scrCursore = 0.0f;  // dove inizia la prossima lettera
static float scrX = 0.0f;        // posizione attuale del robot
static float scrY = 0.0f;
static float scrRotta = 0.0f;    // 0 = verso l'alto del foglio, positivo = verso destra

static float scrUnitaCm  = SARO_SCRITTURA_UNITA_CM;
static float scrSecCm    = SARO_SCRITTURA_SEC_PER_CM;
static float scrSecGrado = SARO_SCRITTURA_SEC_PER_GRADO;
static float scrPausa    = SARO_SCRITTURA_PAUSA_S;

// Per ogni lettera: numero di punti n, poi n coppie x,y. Ordine A..Z.
static const uint8_t glifi[] PROGMEM = {
  6, 0,0, 2,6, 3,3, 1,3, 3,3, 4,0, // A
  12, 0,0, 0,6, 3,6, 4,5, 4,4, 3,3, 0,3, 3,3, 4,2, 4,1, 3,0, 0,0, // B
  6, 0,0, 0,6, 4,6, 0,6, 0,0, 4,0, // C
  7, 0,0, 0,6, 2,6, 4,4, 4,2, 2,0, 0,0, // D
  9, 0,0, 0,6, 4,6, 0,6, 0,3, 3,3, 0,3, 0,0, 4,0, // E
  8, 0,0, 0,6, 4,6, 0,6, 0,3, 3,3, 0,3, 0,0, // F
  10, 0,0, 0,6, 4,6, 0,6, 0,0, 4,0, 4,3, 2,3, 4,3, 4,0, // G
  6, 0,0, 0,6, 0,3, 4,3, 4,6, 4,0, // H
  8, 0,0, 4,0, 2,0, 2,6, 0,6, 4,6, 2,6, 2,0, // I
  6, 1,0, 3,0, 4,1, 4,6, 4,1, 3,0, // J
  6, 0,0, 0,6, 0,3, 4,6, 0,3, 4,0, // K
  4, 0,0, 0,6, 0,0, 4,0, // L
  5, 0,0, 0,6, 2,3, 4,6, 4,0, // M
  5, 0,0, 0,6, 4,0, 4,6, 4,0, // N
  5, 0,0, 0,6, 4,6, 4,0, 0,0, // O
  8, 0,0, 0,6, 3,6, 4,5, 4,4, 3,3, 0,3, 0,0, // P
  8, 0,0, 0,6, 4,6, 4,0, 0,0, 4,0, 2,2, 4,0, // Q
  9, 0,0, 0,6, 3,6, 4,5, 4,4, 3,3, 0,3, 3,3, 4,0, // R
  10, 0,0, 4,0, 4,3, 0,3, 0,6, 4,6, 0,6, 0,3, 4,3, 4,0, // S
  7, 0,0, 2,0, 2,6, 0,6, 4,6, 2,6, 2,0, // T
  6, 0,0, 0,6, 0,0, 4,0, 4,6, 4,0, // U
  5, 2,0, 0,6, 2,0, 4,6, 2,0, // V
  7, 1,0, 0,6, 1,0, 2,4, 3,0, 4,6, 3,0, // W
  6, 0,0, 4,6, 2,3, 0,6, 2,3, 4,0, // X
  7, 2,0, 2,3, 0,6, 2,3, 4,6, 2,3, 2,0, // Y
  6, 0,0, 4,0, 0,6, 4,6, 0,6, 4,0, // Z
};

// Porta la rotta del robot all'angolo indicato (gradi, 0 = su, + = destra).
static void scrGira(Saro& s, float angolo) {
  float d = angolo - scrRotta;
  while (d > 180.0f)   d -= 360.0f;
  while (d <= -180.0f) d += 360.0f;

  if (fabsf(d) >= 0.5f) {
    if (d > 0.0f) s.destra(d * scrSecGrado);
    else          s.sinistra(-d * scrSecGrado);
    s.aspetta(scrPausa);
  }
  scrRotta = angolo;
}

// Va dal punto attuale a (x, y): prima gira, poi avanza.
static void scrVaiA(Saro& s, float x, float y) {
  float dx = x - scrX;
  float dy = y - scrY;
  float dist = sqrtf(dx * dx + dy * dy);
  if (dist < 0.001f) return;

  scrGira(s, atan2f(dx, dy) * 180.0f / PI);
  s.avanti(dist * scrUnitaCm * scrSecCm);
  s.aspetta(scrPausa);
  scrX = x;
  scrY = y;
}

// Disegna la lettera di indice idx (0 = A ... 25 = Z) al cursore.
static void scrLettera(Saro& s, uint8_t idx) {
  const uint8_t* p = glifi;
  for (uint8_t i = 0; i < idx; i++) {
    p += 1 + 2 * pgm_read_byte(p);
  }

  const uint8_t n = pgm_read_byte(p++);
  const float ox = scrCursore;

  // Si assume di essere all'inizio della lettera, rivolti verso l'alto.
  scrX = ox;
  scrY = 0.0f;

  for (uint8_t k = 0; k < n; k++) {
    const float x = ox + (float)pgm_read_byte(p++);
    const float y = (float)pgm_read_byte(p++);
    scrVaiA(s, x, y);
  }

  // Si porta all'inizio della lettera successiva e si rimette dritto.
  scrVaiA(s, ox + SARO_LETTERA_AVANZAMENTO, 0.0f);
  scrGira(s, 0.0f);
  scrCursore = ox + SARO_LETTERA_AVANZAMENTO;
}

void Saro::inizioScrittura() {
  _assicuraInizio();
  scrCursore = 0.0f;
  scrX = 0.0f;
  scrY = 0.0f;
  scrRotta = 0.0f;
}

bool Saro::impostaCalibrazioneScrittura(float unitaCm, float secPerCm,
                                        float secPerGrado, float pausaSec) {
  if (!isfinite(unitaCm) || unitaCm <= 0.0f ||
      !isfinite(secPerCm) || secPerCm <= 0.0f ||
      !isfinite(secPerGrado) || secPerGrado <= 0.0f ||
      !isfinite(pausaSec) || pausaSec < 0.0f) {
    return false;
  }
  scrUnitaCm = unitaCm;
  scrSecCm = secPerCm;
  scrSecGrado = secPerGrado;
  scrPausa = pausaSec;
  return true;
}

void Saro::lettera(char c) {
  _assicuraInizio();
  if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');

  if (c >= 'A' && c <= 'Z') {
    scrLettera(*this, (uint8_t)(c - 'A'));
  } else if (c == ' ') {
    scrVaiA(*this, scrCursore + SARO_SPAZIO_PAROLE, 0.0f);
    scrGira(*this, 0.0f);
    scrCursore += SARO_SPAZIO_PAROLE;
  }
  // Gli altri caratteri vengono ignorati.
}

void Saro::scrivi(const char* testo) {
  _assicuraInizio();
  if (!testo) return;
  while (*testo) {
    lettera(*testo);
    testo++;
  }
}

void Saro::letteraA() { lettera('A'); }
void Saro::letteraB() { lettera('B'); }
void Saro::letteraC() { lettera('C'); }
void Saro::letteraD() { lettera('D'); }
void Saro::letteraE() { lettera('E'); }
void Saro::letteraF() { lettera('F'); }
void Saro::letteraG() { lettera('G'); }
void Saro::letteraH() { lettera('H'); }
void Saro::letteraI() { lettera('I'); }
void Saro::letteraJ() { lettera('J'); }
void Saro::letteraK() { lettera('K'); }
void Saro::letteraL() { lettera('L'); }
void Saro::letteraM() { lettera('M'); }
void Saro::letteraN() { lettera('N'); }
void Saro::letteraO() { lettera('O'); }
void Saro::letteraP() { lettera('P'); }
void Saro::letteraQ() { lettera('Q'); }
void Saro::letteraR() { lettera('R'); }
void Saro::letteraS() { lettera('S'); }
void Saro::letteraT() { lettera('T'); }
void Saro::letteraU() { lettera('U'); }
void Saro::letteraV() { lettera('V'); }
void Saro::letteraW() { lettera('W'); }
void Saro::letteraX() { lettera('X'); }
void Saro::letteraY() { lettera('Y'); }
void Saro::letteraZ() { lettera('Z'); }
