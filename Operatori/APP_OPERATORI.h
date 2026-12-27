// Operatori: oscillatore FM a due operatori, app a tutto schermo per O_C Phazerville (T32)
//
//   Due lettere, A e B: ognuna e' un oscillatore. Lontane sono due sinusoidi pulite;
//   piu' si avvicinano e si mischiano, piu' ognuna modula la fase dell'altra (FM).
//   Vicino   = la distanza tra le lettere, cioe' quanta FM
//   Rapporto = quanto corre B rispetto ad A, da 0,25 a 8
//   Ritorno  = ogni lettera modula anche se stessa: da sinusoide a dente di sega
//   Colpo    = quanto le lettere si scontrano a ogni trigger in TR1 (solo a mano)
//   A, B = le due lettere   C = le due insieme   D = sinusoide, un'ottava sotto A
//   TR1 = colpo    TR2 = sync
//   CV1 = intonazione (1 V/oct)   CV2 = Vicino   CV3 = Rapporto   CV4 = Ritorno
//   I CV si sommano alla manopola (6 V = tutta la corsa)
//   Encoder sinistro = quale parametro   (premi: un colpo a mano)
//   Encoder destro   = il suo valore     (premi: scambio <-> intreccio)
//   Pulsanti su e giu' = ottava
//   Le scritte si vedono solo quando tocchi un comando.
//
// Per attivarla: -DENABLE_APP_OPERATORI in platformio.ini e in OC_apps.cpp
//   #include "APP_OPERATORI.h"
//   DECLARE_APP('A','B', "Operatori", OPERATORI),

#ifdef ENABLE_APP_OPERATORI

#include "HSApplication.h"
#include "tideslite.h"

class Operatori : public HSApplication {
public:
  enum { VICINO, RAPPORTO, RITORNO, COLPO, PARAMETERS };

  struct Saved {
    uint8_t near, ratio, back, hit;
    uint8_t octave;
    uint8_t mode; // bit 0 = intreccio, poi il parametro scelto
  };

  void Start() {}
  void Resume() {}

  void Controller() {
    if (text_ticks > 0) --text_ticks;
    roll += 151; // 0,15 cicli al secondo, solo per lo schermo

    // Un filo di inerzia toglie il fruscio dell'ingresso; arriva in circa 1 ms
    const int target = constrain((octave + 1) * 1536 + In(0), 0, PITCH_MAX) << 8;
    pitch += (target - pitch) / 4;
    if (Clock(1)) Sync();
    if (Clock(0) && value[COLPO]) Strike(Position(COLPO));
    Tick(ComputePhaseIncrement((pitch + 128) >> 8));
  }

  // Butta le lettere una contro l'altra; poi tornano da sole al loro posto
  void Strike(int force) {
    strike_force = force;
    rising = true;
  }
  void StrikeByHand() { Strike(FULL); }

  void Tick(uint32_t inc_a) {
    int v[PARAMETERS];
    for (int i = 0; i < PARAMETERS; ++i) v[i] = Position(i);
    Modulate(v[VICINO], 1, 0, FULL);
    Modulate(v[RAPPORTO], 2, 0, FULL);
    Modulate(v[RITORNO], 3, 0, FULL);
    for (int i = 0; i < PARAMETERS; ++i) now[i] = v[i];
    MoveLetters(v[VICINO]);
    ChooseRatio(v[RAPPORTO]);

    // Se B supererebbe il limite del modulo scende di un'ottava
    uint64_t wide = uint64_t(inc_a) * kRatio[ratio] >> 16;
    while (wide > TOP) wide >>= 1;
    const uint32_t inc_b = wide;

    const uint32_t before = phase_a;
    phase_a += inc_a;
    if (phase_a < before) low_half = !low_half;
    phase_b += inc_b;

    const int amount = Depth(closeness >> 15, tangled);
    const int soft = FULL - v[RITORNO] / 2;
    const int depth_a = min(amount, int(int64_t(Room(inc_a, inc_b)) * soft >> 15));
    const int depth_b = min(amount, int(int64_t(Room(inc_b, inc_a)) * soft >> 15));
    const int back = v[RITORNO] * 24904 >> 15; // 0,19 giri al massimo
    const int back_a = back * Calm(inc_a) >> 14;
    const int back_b = back * Calm(inc_b) >> 14;

    const int a = Sine(phase_a + Average(a1 + a2, back_a)) >> 8;
    const int b = Sine(phase_b + Average(b1 + b2, back_b)) >> 8;
    a2 = a1;
    a1 = a;
    b2 = b1;
    b1 = b;

    // Scambio: ognuna riceve l'altra pulita. Intreccio: gia' modulata, e il giro si chiude
    const int x = Sine(phase_a + Average(a1 + a2, back_a) + Shift(tangled ? loop_b : b, depth_a)) >> 8;
    const int y = Sine(phase_b + Average(b1 + b2, back_b) + Shift(tangled ? loop_a : a, depth_b)) >> 8;
    loop_a = tangled ? (loop_a + x) / 2 : x;
    loop_b = tangled ? (loop_b + y) / 2 : y;

    Out(0, ToCV(x));
    Out(1, ToCV(y));
    Out(2, ToCV((x + y) / 2));
    Out(3, ToCV(Sine((phase_a >> 1) | (low_half ? 0x80000000u : 0)) >> 8));
  }

  void Sync() {
    phase_a = phase_b = 0;
    a1 = a2 = b1 = b2 = loop_a = loop_b = 0;
    low_half = false;
  }

  void View() {
    DrawFigure();
    if (text_ticks > 0) DrawText();
  }

  // Le due lettere, piene; dove si sovrappongono il bianco torna nero.
  // Ogni riga si sposta con l'onda di quella lettera: lontane sono dritte, vicine si contorcono
  void DrawFigure() const {
    const int k = closeness >> 15, r = now[RITORNO];
    const uint32_t times = kRatio[ratio], start = roll;
    const int depth = Depth(k, tangled), back = r * 24904 >> 15;
    const int gap = 38 * (FULL - k);                             // pixel x 2^15
    const int sway = 9 * int(uint32_t(k) * k >> 15) + 5 * r;     // pixel x 2^15

    for (int y = 0; y < ROWS; ++y) {
      const uint32_t p = start + y * ((1u << 24) / ROWS); // cicli x 2^24
      const uint32_t pa = p << 8, pb = uint64_t(p) * times >> 8;
      const int a = Own(pa, back), b = Own(pb, back);
      const int wa = Sine(pa + Shift(a, back) + Shift(b, depth)) >> 8;
      const int wb = Sine(pb + Shift(b, back) + Shift(a, depth)) >> 8;
      const int xa = (HOME - gap + int(int64_t(sway) * wa >> 15)) >> 15;
      const int xb = (HOME + gap + int(int64_t(sway) * wb >> 15)) >> 15;

      uint32_t row[4] = {0, 0, 0, 0};
      Stamp(row, kLetterA[y], xa);
      Stamp(row, kLetterB[y], xb);
      for (int x = 0; x < 128; ++x) {
        if (!Lit(row, x)) continue;
        const int from = x;
        while (x < 127 && Lit(row, x + 1)) ++x;
        gfxLine(from, y + 5, x, y + 5);
      }
    }
  }

  void TurnParameter(int direction) {
    parameter = (parameter + (direction > 0 ? 1 : PARAMETERS - 1)) % PARAMETERS;
    Show(TEXT_VALUE);
  }
  void TurnValue(int direction) {
    static constexpr int8_t kStep[PARAMETERS] = {2, 1, 5, 5};
    const int p = parameter;
    value[p] = constrain(value[p] + (direction > 0 ? kStep[p] : -kStep[p]), 0, Highest(p));
    Show(TEXT_VALUE);
  }
  void ToggleTangle() {
    tangled = !tangled;
    Show(TEXT_TANGLE);
  }
  void ShiftOctave(int direction) {
    octave = constrain(octave + direction, 0, 5);
    Show(TEXT_OCTAVE);
  }

  Saved Save() const {
    return Saved{uint8_t(value[VICINO]), uint8_t(value[RAPPORTO]), uint8_t(value[RITORNO]), uint8_t(value[COLPO]),
                 uint8_t(octave), uint8_t(parameter << 1 | (tangled ? 1 : 0))};
  }
  void Restore(const Saved &s) {
    const int v[PARAMETERS] = {s.near, s.ratio, s.back, s.hit};
    for (int i = 0; i < PARAMETERS; ++i) value[i] = min(v[i], Highest(i));
    octave = min(int(s.octave), 5);
    tangled = s.mode & 1;
    parameter = (s.mode >> 1) % PARAMETERS;
  }

private:
  static constexpr int RATIOS = 16;
  static constexpr int FULL = 32768;              // corsa intera di un parametro
  static constexpr int ROWS = 54;                 // altezza delle lettere
  static constexpr int LETTER = 50;               // larghezza delle lettere
  static constexpr int HOME = 40 << 15;           // le lettere una sull'altra, al centro (39,5 piu' l'arrotondamento)
  static constexpr int PITCH_MAX = 9 * 1536;
  static constexpr uint32_t TOP = 1932699467u;    // 7500 Hz, come passo della fase
  static constexpr int TEXT_TIME = 16667 * 5 / 2; // 2,5 secondi
  enum Text { TEXT_VALUE, TEXT_TANGLE, TEXT_OCTAVE };

  // Le profondita' sono in giri di fase x 2^17: cosi' onda (x 2^15) per profondita' da' la fase su 32 bit
  static uint32_t Shift(int wave, int depth) { return uint32_t(int64_t(wave) * depth); }
  static uint32_t Average(int sum, int depth) { return uint32_t(int64_t(sum) * depth >> 1); }

  static int Highest(int p) { return p == RAPPORTO ? RATIOS - 1 : 100; }
  int Position(int p) const {
    const int range = Highest(p);
    return (value[p] * FULL + range / 2) / range;
  }

  // Quanto si modulano: piano da lontano, forte quando si toccano
  static int Depth(int k, bool tangle) {
    const uint32_t square = uint32_t(k) * k >> 15;
    return uint64_t(square) * (tangle ? 54526 : 170394) >> 15;
  }
  // Sulle note alte la modulazione si ferma prima che il suono superi il limite del modulo
  static int Room(uint32_t carrier, uint32_t modulator) {
    if (carrier >= TOP) return 0;
    const uint32_t space = TOP - carrier;
    if (space / 10 >= modulator) return 200000;
    const int x = int(space / (modulator >> 14)) - 16384;
    return x > 0 ? int(int64_t(x) * 8 * 10430 >> 16) : 0;
  }
  static int Calm(uint32_t increment) {
    if (increment <= TOP / 17) return 16384;
    if (increment >= TOP) return 0;
    return constrain((int(TOP / (increment >> 14)) - 16384) / 16, 0, 16384);
  }

  // closeness e punch vanno da 0 a 1, x 2^30
  void MoveLetters(int wanted) {
    if (rising) {
      punch += 16105805;
      if (punch >= ONE) {
        punch = ONE;
        rising = false;
      }
    } else {
      punch -= int64_t(punch) * 386540 >> 30;
    }
    const int push = int64_t(strike_force) * punch >> 30;
    const int target = (wanted << 15) + (FULL - wanted) * push;
    closeness += int64_t(target - closeness) * 38653950 >> 30;
  }
  static constexpr int ONE = 1 << 30;

  // Un po' di gioco, cosi' un CV fermo sul confine non fa saltare il rapporto
  void ChooseRatio(int v) {
    const int x = v * (RATIOS - 1);
    if (abs(x - ratio * FULL) > FULL * 6 / 10) ratio = (x + FULL / 2) >> 15;
  }

  static int Own(uint32_t p, int back) {
    int s = Sine(p) >> 8;
    for (int i = 0; i < 2; ++i) s = Sine(p + Shift(s, back)) >> 8;
    return s;
  }
  static bool Lit(const uint32_t *row, int x) { return row[x >> 5] >> (x & 31) & 1; }
  static void Stamp(uint32_t *row, uint64_t letter, int x) {
    for (int i = 0; i < LETTER; ++i, ++x)
      if ((letter >> i & 1) && x >= 0 && x < 128) row[x >> 5] ^= 1u << (x & 31);
  }

  // Da -1 a 1, x 2^23
  static int Sine(uint32_t p) {
    const uint32_t half = p & 0x7fffffffu;
    const uint32_t q = half <= 0x40000000u ? half : 0x80000000u - half;
    const uint32_t i = q >> 24;
    const int frac = (q >> 8) & 0xffff;
    const int a = kQuarterSine[i];
    const int v = (a << 8) + (((kQuarterSine[i + 1] - a) * frac) >> 8);
    return (p & 0x80000000u) ? -v : v;
  }
  static int ToCV(int v) { return v * HSAPPLICATION_3V / 32767; }

  void Show(Text what) {
    text = what;
    text_ticks = TEXT_TIME;
  }

  void DrawText() const {
    static constexpr const char *kName[PARAMETERS] = {"VICINO", "RAPPORTO", "RITORNO", "COLPO"};
    char word[8];
    if (text == TEXT_TANGLE) {
      Print(tangled ? "INTRECCIO" : "SCAMBIO", 2, 2);
    } else if (text == TEXT_OCTAVE) {
      word[0] = 'C';
      word[1] = '0' + octave;
      word[2] = 0;
      Print(word, 2, 2);
    } else {
      const int p = parameter, n = value[p];
      const char *shown = word;
      if (p == RAPPORTO) {
        shown = kLabel[n];
      } else {
        char *c = word;
        if (n >= 100) *c++ = '1';
        if (n >= 10) *c++ = '0' + n / 10 % 10;
        *c++ = '0' + n % 10;
        *c = 0;
      }
      Print(kName[p], 2, 2);
      Print(shown, 2, 10);
      gfxInvert(1, 9, strlen(shown) * 4 + 1, 7);
    }
  }
  // Caratteri 3x5, piu' piccoli di quelli del modulo
  static void Print(const char *s, int x, int y) {
    static constexpr char kLetters[] = "ABCEILMNOPRSTV0123456789.";
    static constexpr uint16_t kGlyph[] = {
      0x2BED, 0x6BAE, 0x3923, 0x79A7, 0x7497, 0x4927, 0x5FED, 0x6B6D, 0x2B6A, 0x6BA4, 0x6BAD, 0x388E, 0x7492,
      0x5B6A, 0x7B6F, 0x2C97, 0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39AA, 0x7252, 0x7BEF, 0x7BCE, 0x0002};
    graphics.clearRect(x - 2, y - 2, strlen(s) * 4 + 3, 9);
    for (int c = 0; s[c]; ++c) {
      const char *at = strchr(kLetters, s[c]);
      if (!at) continue;
      const int bits = kGlyph[at - kLetters];
      for (int p = 0; p < 15; ++p)
        if (bits >> (14 - p) & 1) gfxPixel(x + c * 4 + p % 3, y + p / 3);
    }
  }

  // Rapporti x 65536
  static constexpr uint32_t kRatio[RATIOS] = {16384, 32768, 49152, 65536, 81920, 92406, 98304, 131072,
                                              157942, 196608, 229376, 262144, 327680, 393216, 458752, 524288};
  static constexpr const char *kLabel[RATIOS] = {"0.25", "0.5", "0.75", "1", "1.25", "1.41", "1.5", "2",
                                                 "2.41", "3", "3.5", "4", "5", "6", "7", "8"};
  // Un quarto di seno, da 0 a 90 gradi
  static constexpr int16_t kQuarterSine[66] = {
      0, 804, 1608, 2410, 3212, 4011, 4808, 5602, 6393, 7179, 7962,
      8739, 9512, 10278, 11039, 11793, 12539, 13279, 14010, 14732, 15446, 16151,
      16846, 17530, 18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594, 23170,
      23731, 24279, 24811, 25329, 25832, 26319, 26790, 27245, 27683, 28105, 28510,
      28898, 29268, 29621, 29956, 30273, 30571, 30852, 31113, 31356, 31580, 31785,
      31971, 32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757, 32767, 32767,
  };
  // Le lettere, una riga per numero; il primo bit e' il pixel piu' a sinistra
  static constexpr uint64_t kLetterA[ROWS] = {
      0x7ff80000ull, 0x7ff80000ull, 0xfffc0000ull, 0xfffc0000ull, 0xfffc0000ull, 0x1fffe0000ull,
      0x1fffe0000ull, 0x1fffe0000ull, 0x3ffff0000ull, 0x3ffff0000ull, 0x7ffff8000ull, 0x7ffff8000ull,
      0x7ffff8000ull, 0xfffffc000ull, 0xfffffc000ull, 0xfffffc000ull, 0x1fffffe000ull, 0x1fffffe000ull,
      0x1fffffe000ull, 0x3ffffff000ull, 0x3ffffff000ull, 0x3ffffff000ull, 0x7ffcfff800ull, 0x7ffcfff800ull,
      0x7ffcfff800ull, 0xfff87ffc00ull, 0xfff87ffc00ull, 0xfff03ffc00ull, 0x1fff03ffe00ull, 0x1fff03ffe00ull,
      0x3ffe01fff00ull, 0x3ffe01fff00ull, 0x3ffffffff00ull, 0x7ffffffff80ull, 0x7ffffffff80ull, 0x7ffffffff80ull,
      0xfffffffffc0ull, 0xfffffffffc0ull, 0xfffffffffc0ull, 0x1fffffffffe0ull, 0x1fffffffffe0ull, 0x1fff0003ffe0ull,
      0x3ffe0001fff0ull, 0x3ffe0001fff0ull, 0x3ffe0001fff0ull, 0x7ffc0000fff8ull, 0x7ffc0000fff8ull, 0xfff800007ffcull,
      0xfff800007ffcull, 0xfff800007ffcull, 0x1fff000003ffeull, 0x1fff000003ffeull, 0x1fff000003ffeull, 0x3ffe000001fffull,
  };
  static constexpr uint64_t kLetterB[ROWS] = {
      0x7ffffff0ull, 0x7fffffff0ull, 0x1ffffffff0ull, 0x3ffffffff0ull, 0xfffffffff0ull, 0x1fffffffff0ull,
      0x3fffffffff0ull, 0x3fffffffff0ull, 0x7fffffffff0ull, 0xfffc000fff0ull, 0xfff8000fff0ull, 0xfff0000fff0ull,
      0xfff0000fff0ull, 0xfff0000fff0ull, 0xfff0000fff0ull, 0xfff0000fff0ull, 0xfff0000fff0ull, 0xfff8000fff0ull,
      0xfffc000fff0ull, 0x7fffffffff0ull, 0x3fffffffff0ull, 0x3fffffffff0ull, 0x1fffffffff0ull, 0xfffffffff0ull,
      0x3ffffffff0ull, 0x1ffffffff0ull, 0x7fffffff0ull, 0xfffffffff0ull, 0x3fffffffff0ull, 0x7fffffffff0ull,
      0x1ffffffffff0ull, 0x3ffffffffff0ull, 0x7ffffffffff0ull, 0x7ffffffffff0ull, 0xfffffffffff0ull, 0x1fff80000fff0ull,
      0x1fff00000fff0ull, 0x1ffe00000fff0ull, 0x1ffe00000fff0ull, 0x1ffe00000fff0ull, 0x1ffe00000fff0ull, 0x1ffe00000fff0ull,
      0x1ffe00000fff0ull, 0x1fff00000fff0ull, 0x1fff80000fff0ull, 0xfffffffffff0ull, 0x7ffffffffff0ull, 0x7ffffffffff0ull,
      0x3ffffffffff0ull, 0x1ffffffffff0ull, 0x7fffffffff0ull, 0x3fffffffff0ull, 0xfffffffff0ull, 0xffffffff0ull,
  };

  int value[PARAMETERS] = {0, 7, 0, 0};
  int parameter = 0;
  int octave = 2;
  volatile bool tangled = false;

  uint32_t phase_a = 0, phase_b = 0;
  bool low_half = false;
  int a1 = 0, a2 = 0, b1 = 0, b2 = 0; // ultimi due valori, per il ritorno
  int loop_a = 0, loop_b = 0;
  int pitch = 3 * 1536 << 8;

  volatile int strike_force = 0;
  volatile bool rising = false;
  int punch = 0;
  volatile int closeness = 0;
  volatile int ratio = 7;
  volatile uint32_t roll = 0;
  volatile int now[PARAMETERS] = {0, 0, 0, 0};

  volatile int text = TEXT_VALUE;
  volatile int text_ticks = 0;
};

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr uint32_t Operatori::kRatio[];
constexpr const char *Operatori::kLabel[];
constexpr int16_t Operatori::kQuarterSine[];
constexpr uint64_t Operatori::kLetterA[];
constexpr uint64_t Operatori::kLetterB[];

Operatori operatori_instance;

void OPERATORI_init() { operatori_instance.BaseStart(); }
static constexpr size_t OPERATORI_storageSize() { return sizeof(Operatori::Saved); }
static size_t OPERATORI_save(void *storage) {
  const Operatori::Saved s = operatori_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t OPERATORI_restore(const void *storage) {
  Operatori::Saved s;
  memcpy(&s, storage, sizeof(s));
  operatori_instance.Restore(s);
  return sizeof(s);
}
void OPERATORI_isr() { operatori_instance.BaseController(); }
void OPERATORI_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) operatori_instance.Resume();
}
void OPERATORI_loop() {}
void OPERATORI_menu() { operatori_instance.BaseView(); }
void OPERATORI_screensaver() { operatori_instance.DrawFigure(); }

void OPERATORI_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_L) operatori_instance.StrikeByHand();
  if (event.control == OC::CONTROL_BUTTON_R) operatori_instance.ToggleTangle();
  if (event.control == OC::CONTROL_BUTTON_UP) operatori_instance.ShiftOctave(1);
  if (event.control == OC::CONTROL_BUTTON_DOWN) operatori_instance.ShiftOctave(-1);
}
void OPERATORI_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) operatori_instance.TurnParameter(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) operatori_instance.TurnValue(event.value);
}

#endif // ENABLE_APP_OPERATORI
