// Spigolo: oscillatore stereo a poligoni, app a tutto schermo per O_C Phazerville (T32)
//
//   Un punto percorre una figura: la sua X esce da A, la sua Y da B, da -3 a +3 V.
//   Con tutto a zero la figura e' un cerchio, cioe' una sinusoide pura.
//   Angoli = dal cerchio a 24 lati, poi sempre meno fino a 2,5
//   Denti  = inclina i lati
//   Giro   = ruota la figura; oltre 50 segue la nota e diventa timbro (la nota non cambia)
//   Piega  = sopra lo zero piega ai bordi, sotto lo zero abbassa il volume di A e B
//   C = un'ottava sotto, D = sinusoide pulita
//   TR1 = sync    CV1 = intonazione (1 V/oct)
//   CV2 = Angoli  CV3 = Giro  CV4 = Piega: si sommano alla manopola (6 V = tutta la corsa)
//   Denti si regola solo a mano
//   Encoder sinistro = quale parametro
//   Encoder destro   = il suo valore   (premi: lato spezzato <-> continuo)
//   Pulsanti su e giu' = ottava
//   Le scritte si vedono solo quando tocchi un comando.
//
// Per attivarla: -DENABLE_APP_SPIGOLO in platformio.ini e in OC_apps.cpp
//   #include "APP_SPIGOLO.h"
//   DECLARE_APP('S','P', "Spigolo", SPIGOLO),

#ifdef ENABLE_APP_SPIGOLO

#include "HSApplication.h"
#include "tideslite.h"

class Spigolo : public HSApplication {
public:
  enum { ANGOLI, DENTI, GIRO, PIEGA, PARAMETERS };

  struct Saved {
    uint8_t sides, teeth;
    int8_t roll, fold;
    uint8_t octave;
    uint8_t mode; // bit 0 = continuo, poi il parametro scelto
  };

  void Start() {}
  void Resume() {}

  void Controller() {
    if (text_ticks > 0) --text_ticks;
    drift += 10307; // 0,04 giri al secondo, solo per lo schermo

    // Un filo di inerzia toglie il fruscio dell'ingresso; arriva in circa 1 ms
    const int target = constrain((octave + 1) * 1536 + In(0), 0, PITCH_MAX) << 8;
    pitch += (target - pitch) / 4;
    if (Clock(0)) Sync();
    Tick(ComputePhaseIncrement((pitch + 128) >> 8));
  }

  void Tick(uint32_t increment) {
    int v[PARAMETERS];
    for (int i = 0; i < PARAMETERS; ++i) v[i] = Position(i);
    Modulate(v[ANGOLI], 1, 0, FULL);
    Modulate(v[GIRO], 2, 0, FULL);
    Modulate(v[PIEGA], 3, 0, FULL);
    for (int i = 0; i < PARAMETERS; ++i) now[i] = v[i];

    const Shape s = MakeShape(v);
    const int32_t spin = Spin(v[GIRO], increment);
    const uint32_t before = phase;
    phase += increment;
    if (phase < before) low_half = !low_half;
    turned += spin;

    // Continuo: la posizione sul lato non riparte a ogni giro
    if (!continuous || !s.side) {
      along = s.side ? (phase - turned) % s.side : 0;
    } else {
      if (s.side != last_side && last_side) along = uint64_t(along) * s.side / last_side;
      along = (along + (increment - spin)) % s.side;
    }
    last_side = s.side;

    int x, y;
    Point(s, phase, along, x, y);
    Out(0, ToCV(x));
    Out(1, ToCV(y));
    Out(2, ToCV(Sine((phase >> 1) | (low_half ? 0x80000000u : 0)) >> 8));
    Out(3, ToCV(Sine(phase) >> 8));
  }

  void Sync() {
    phase = 0;
    along = 0;
    low_half = false;
  }

  void View() {
    DrawFigure();
    if (text_ticks > 0) DrawText();
  }

  // Col Giro veloce si vedono tre passaggi del percorso vero, che scorre piano
  void DrawFigure() const {
    int v[PARAMETERS];
    for (int i = 0; i < PARAMETERS; ++i) v[i] = now[i];
    const Shape s = MakeShape(v);
    const bool fast = IsFast(v[GIRO]);
    const bool cycle = continuous && s.side;
    const int turns = cycle && strchr(kLabel[value[ANGOLI]], '.') ? 4 : fast ? 3 : 1;

    const uint32_t step = 0xffffffffu / POINTS + 1;
    const int32_t roll = fast ? int64_t(Ratio(v[GIRO])) * step >> 20 : 0;
    uint32_t angle = 0, turn = fast ? drift : turned;
    uint32_t at = cycle ? (s.side - turn % s.side) % s.side : 0;

    int x0 = 0, y0 = 0;
    for (int i = 0; i <= POINTS * turns; ++i) {
      int x, y;
      Point(s, angle, cycle ? at : s.side ? (angle - turn) % s.side : 0, x, y);
      x = 64 + (x * 61 >> 16);
      y = 32 - ((y * 61 + 65535) >> 16);
      if (!i) gfxPixel(x, y);
      else if (x != x0 || y != y0) gfxLine(x0, y0, x, y);
      x0 = x;
      y0 = y;
      angle += step;
      turn += roll;
      if (cycle) at = (at + (step - roll)) % s.side;
    }
  }

  void TurnParameter(int direction) {
    parameter = (parameter + (direction > 0 ? 1 : PARAMETERS - 1)) % PARAMETERS;
    Show(TEXT_VALUE);
  }
  void TurnValue(int direction) {
    const int p = parameter, step = p == ANGOLI ? 1 : 5;
    value[p] = constrain(value[p] + (direction > 0 ? step : -step), Lowest(p), Highest(p));
    Show(TEXT_VALUE);
  }
  void ToggleCycle() {
    continuous = !continuous;
    Show(TEXT_CYCLE);
  }
  void ShiftOctave(int direction) {
    octave = constrain(octave + direction, 0, 5);
    Show(TEXT_OCTAVE);
  }

  Saved Save() const {
    return Saved{uint8_t(value[ANGOLI]), uint8_t(value[DENTI]), int8_t(value[GIRO]), int8_t(value[PIEGA]),
                 uint8_t(octave), uint8_t(parameter << 1 | (continuous ? 1 : 0))};
  }
  void Restore(const Saved &s) {
    const int v[PARAMETERS] = {s.sides, s.teeth, s.roll, s.fold};
    for (int i = 0; i < PARAMETERS; ++i) value[i] = constrain(v[i], Lowest(i), Highest(i));
    octave = min(int(s.octave), 5);
    continuous = s.mode & 1;
    parameter = (s.mode >> 1) % PARAMETERS;
  }

private:
  static constexpr int SHAPES = 23;
  static constexpr int FULL = 32768;   // corsa intera di un parametro
  static constexpr int HALF = FULL / 2; // lo zero di Giro e Piega
  static constexpr uint32_t QUARTER = 0x40000000u; // 90 gradi
  static constexpr int PITCH_MAX = 9 * 1536;
  static constexpr int POINTS = 480;   // punti disegnati per ogni giro
  static constexpr int TEXT_TIME = 16667 * 5 / 2; // 2,5 secondi
  enum Text { TEXT_VALUE, TEXT_CYCLE, TEXT_OCTAVE };

  // Gli angoli sono frazioni di giro su 32 bit: un giro intero torna a zero da solo
  struct Shape {
    uint32_t side;  // quanto giro occupa un lato; 0 = cerchio
    uint32_t start; // angolo da cui parte il lato, visto dal suo centro
    uint32_t reach; // distanza dal centro, x 2^31, prima della divisione
    int gain;       // x 8192
  };

  static int Lowest(int p) { return p == GIRO || p == PIEGA ? -100 : 0; }
  static int Highest(int p) { return p == ANGOLI ? SHAPES - 1 : 100; }
  int Position(int p) const {
    const int low = Lowest(p), range = Highest(p) - low;
    return ((value[p] - low) * FULL + range / 2) / range;
  }

  static Shape MakeShape(const int *v) {
    Shape s;
    const int a = v[ANGOLI] * (SHAPES - 1), i = min(a >> 15, SHAPES - 2);
    const uint32_t frac = a - (i << 15);
    // Quando un parametro e' fermo su un valore, niente mezzi passi da arrotondamento
    const uint32_t near = frac < SHAPES ? 0 : frac > uint32_t(FULL - SHAPES) ? FULL : frac;
    s.side = kSide[i] + int32_t(int64_t(int32_t(kSide[i + 1] - kSide[i])) * near / FULL);
    if (s.side < 430000) s.side = 0;

    // Denti: inclina il lato, al massimo del 70% di quanto si puo'; sfuma verso il cerchio
    const uint32_t half = s.side / 2;
    uint32_t tilt = uint64_t(QUARTER - half) * v[DENTI] * 45875 >> 31;
    if (s.side < 0x20000000u) tilt = uint64_t(tilt) * s.side >> 29;
    s.start = tilt - half;
    s.reach = uint32_t(Sine(half + tilt + QUARTER)) << 8;

    const int fold = v[PIEGA] - HALF;
    s.gain = fold > 0 ? 8192 + fold * 2 : 8192 + fold / 2;
    return s;
  }

  // Il punto a un certo angolo; at = quanta strada ha fatto sul lato
  static void Point(const Shape &s, uint32_t angle, uint32_t at, int &x, int &y) {
    x = Sine(angle + QUARTER) >> 8;
    y = Sine(angle) >> 8;
    if (s.side) {
      const int r = s.reach / (uint32_t(Sine(s.start + at + QUARTER)) >> 7);
      x = x * min(r, 32768) >> 15;
      y = y * min(r, 32768) >> 15;
    }
    x = Fold(x * s.gain >> 13);
    y = Fold(y * s.gain >> 13);
  }

  // La piega di Orbita: ai limiti rimbalza
  static int Fold(int x) {
    const int w = (x + 32767) & 0x1ffff;
    return w < 65536 ? min(w, 65534) - 32767 : 98304 - w;
  }

  static bool IsFast(int v) { return abs(v - HALF) > HALF / 2 + 16; }
  // Tabelle con un valore ogni 5 della manopola
  template <typename T> static T Read(const T (&table)[11], int x) {
    const int i = min(x * 10 / (HALF / 2), 9);
    return table[i] + int64_t(table[i + 1] - table[i]) * (x * 10 - i * (HALF / 2)) / (HALF / 2);
  }
  // Giri per ogni periodo della nota, x 2^20
  static int32_t Ratio(int v) {
    const int32_t r = Read(kFast, min(abs(v - HALF) - HALF / 2, HALF / 2));
    return v < HALF ? -r : r;
  }
  static int32_t Spin(int v, uint32_t increment) {
    if (IsFast(v)) return int64_t(Ratio(v)) * increment >> 20;
    const int32_t r = Read(kSlow, min(abs(v - HALF), HALF / 2));
    return v < HALF ? -r : r;
  }

  // Da -1 a 1, x 2^23
  static int Sine(uint32_t p) {
    const uint32_t half = p & 0x7fffffffu;
    const uint32_t q = half <= QUARTER ? half : 0x80000000u - half;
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
    static constexpr const char *kName[PARAMETERS] = {"ANGOLI", "DENTI", "GIRO", "PIEGA"};
    char word[8];
    if (text == TEXT_CYCLE) {
      Print(continuous ? "CONTINUO" : "SPEZZATO", 2, 2);
    } else if (text == TEXT_OCTAVE) {
      word[0] = 'C';
      word[1] = '0' + octave;
      word[2] = 0;
      Print(word, 2, 2);
    } else {
      const int p = parameter, v = value[p], n = abs(v);
      const char *shown = word;
      if (p == ANGOLI) {
        shown = kLabel[v];
      } else {
        char *c = word;
        if (v < 0) *c++ = '-';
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
    static constexpr char kLetters[] = "ACDEGHILNOPRSTUZ0123456789.-";
    static constexpr uint16_t kGlyph[] = {
      0x2BED, 0x3923, 0x6B6E, 0x79A7, 0x396B, 0x5BED, 0x7497, 0x4927, 0x6B6D, 0x2B6A, 0x6BA4, 0x6BAD,
      0x388E, 0x7492, 0x5B6F, 0x72A7, 0x7B6F, 0x2C97, 0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39AA, 0x7252,
      0x7BEF, 0x7BCE, 0x0002, 0x01C0};
    graphics.clearRect(x - 2, y - 2, strlen(s) * 4 + 3, 9);
    for (int c = 0; s[c]; ++c) {
      const char *at = strchr(kLetters, s[c]);
      if (!at) continue;
      const int bits = kGlyph[at - kLetters];
      for (int p = 0; p < 15; ++p)
        if (bits >> (14 - p) & 1) gfxPixel(x + c * 4 + p % 3, y + p / 3);
    }
  }

  // Quanto giro occupa un lato, dal cerchio a 2,5 lati
  static constexpr uint32_t kSide[SHAPES] = {
      0u, 178956971u, 268435456u, 357913941u, 429496730u, 477218588u, 536870912u, 572662306u,
      613566757u, 660764199u, 715827883u, 780903145u, 858993459u, 904203641u, 954437177u, 1010580540u,
      1073741824u, 1145324612u, 1227133513u, 1321528399u, 1431655765u, 1561806289u, 1717986918u};
  static constexpr const char *kLabel[SHAPES] = {
      "CERCHIO", "24", "16", "12", "10", "9", "8", "7.5", "7", "6.5", "6", "5.5",
      "5", "4.75", "4.5", "4.25", "4", "3.75", "3.5", "3.25", "3", "2.75", "2.5"};
  // Giro lento, da fermo a 3 giri al secondo; veloce, da 0,01 a 0,62 giri per periodo
  static constexpr int32_t kSlow[11] = {
      0, 12252, 19419, 30777, 48778, 77308, 122525, 194189, 307768, 487780, 773079};
  static constexpr int32_t kFast[11] = {
      10486, 15843, 23937, 36167, 54646, 82565, 124748, 188484, 284782, 430281, 650117};
  // Un quarto di seno, da 0 a 90 gradi
  static constexpr int16_t kQuarterSine[66] = {
      0, 804, 1608, 2410, 3212, 4011, 4808, 5602, 6393, 7179, 7962,
      8739, 9512, 10278, 11039, 11793, 12539, 13279, 14010, 14732, 15446, 16151,
      16846, 17530, 18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594, 23170,
      23731, 24279, 24811, 25329, 25832, 26319, 26790, 27245, 27683, 28105, 28510,
      28898, 29268, 29621, 29956, 30273, 30571, 30852, 31113, 31356, 31580, 31785,
      31971, 32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757, 32767, 32767,
  };

  int value[PARAMETERS] = {0, 0, 0, 0};
  int parameter = 0;
  int octave = 2;
  volatile bool continuous = false;

  uint32_t phase = 0;
  bool low_half = false;
  volatile uint32_t turned = 0;
  volatile uint32_t drift = 0;
  uint32_t along = 0;
  uint32_t last_side = 0;
  int pitch = 3 * 1536 << 8;
  volatile int now[PARAMETERS] = {0, 0, HALF, HALF};

  volatile int text = TEXT_VALUE;
  volatile int text_ticks = 0;
};

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr uint32_t Spigolo::kSide[];
constexpr const char *Spigolo::kLabel[];
constexpr int32_t Spigolo::kSlow[];
constexpr int32_t Spigolo::kFast[];
constexpr int16_t Spigolo::kQuarterSine[];

Spigolo spigolo_instance;

void SPIGOLO_init() { spigolo_instance.BaseStart(); }
static constexpr size_t SPIGOLO_storageSize() { return sizeof(Spigolo::Saved); }
static size_t SPIGOLO_save(void *storage) {
  const Spigolo::Saved s = spigolo_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t SPIGOLO_restore(const void *storage) {
  Spigolo::Saved s;
  memcpy(&s, storage, sizeof(s));
  spigolo_instance.Restore(s);
  return sizeof(s);
}
void SPIGOLO_isr() { spigolo_instance.BaseController(); }
void SPIGOLO_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) spigolo_instance.Resume();
}
void SPIGOLO_loop() {}
void SPIGOLO_menu() { spigolo_instance.BaseView(); }
void SPIGOLO_screensaver() { spigolo_instance.DrawFigure(); }

void SPIGOLO_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_R) spigolo_instance.ToggleCycle();
  if (event.control == OC::CONTROL_BUTTON_UP) spigolo_instance.ShiftOctave(1);
  if (event.control == OC::CONTROL_BUTTON_DOWN) spigolo_instance.ShiftOctave(-1);
}
void SPIGOLO_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) spigolo_instance.TurnParameter(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) spigolo_instance.TurnValue(event.value);
}

#endif // ENABLE_APP_SPIGOLO
