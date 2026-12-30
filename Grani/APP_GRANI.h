// Grani: delay granulare, app a tutto schermo per O_C Phazerville (T32)
//
//   Il suono entra da CV1 e resta in memoria per un secondo e mezzo: e' la forma in mezzo
//   allo schermo. Il modulo ne stacca dei pezzettini, i grani, e li suona da quattro uscite.
//   A = normali   B = un'ottava sopra   C = un'ottava sotto   D = al contrario
//   Punto  = dove li prende: 0 e' adesso, 100 e' un secondo e mezzo fa
//   Grana  = quanto sono lunghi, da 10 a 500 millesimi
//   Nuvola = quanti sono (fino a tre insieme per uscita) e quanto sparsi
//   CV1 = il suono   CV2 = Punto   CV3 = Grana   CV4 = Nuvola   (6 V = tutta la corsa)
//   TR1 = con un cavo, un grano per uscita a ogni colpo; senza, partono da soli
//   TR2 = congela finche' il gate e' alto
//   Encoder sinistro = Punto   (premi: congela)
//   Encoder destro   = Grana   (premi: passa a Nuvola e ritorno)
//   Le scritte si vedono solo quando tocchi un comando.
//
// Serve la lettura veloce degli ingressi (KeepFast e fast_value in OC_ADC, vedi isco.patch).
// Per attivarla: -DENABLE_APP_GRANI in platformio.ini e in OC_apps.cpp
//   #include "APP_GRANI.h"
//   DECLARE_APP('G','R', "Grani", GRANI),

#ifdef ENABLE_APP_GRANI

#include "HSApplication.h"
#include "OC_ADC.h"

// Il suono: un numero da 8 bit per campione, fitto vicino allo zero (mu-law)
static constexpr int GRANI_CELLS = 24576;
static int8_t grani_sound[GRANI_CELLS];

class Grani : public HSApplication {
public:
  enum { PUNTO, GRANA, NUVOLA, PARAMETERS };

  struct Saved {
    uint8_t value[PARAMETERS];
    uint8_t cloud; // l'encoder destro sta su Nuvola
  };

  void Start() {}
  void Resume() {}

  void Controller() {
    if (text_ticks > 0) --text_ticks;
    OC::ADC::KeepFast();

    // 3 V = 32768. Il filo di tensione continua si toglie, senno' ogni grano farebbe un tonfo
    const int in = OC::ADC::fast_value(ADC_CHANNEL(0)) * 5 / 3;
    still += ((in * 256) - still) >> 8;

    for (int i = 0; i < PARAMETERS; ++i) {
      const int target = constrain((value[i] * FULL + 50) / 100 + In(i + 1) * 32 / 9, 0, FULL);
      now[i] += ((target << 8) - now[i]) >> 6; // circa 4 ms: toglie il fruscio dell'ingresso
    }
    frozen = by_hand != Gate(1);

    // Un cavo in TR1 comanda i grani; quando i colpi si fermano ripartono da soli
    const bool hit = Clock(0);
    if (hit) {
      patience = cable ? constrain(since * 4, 4 * SECOND, 60 * SECOND) : 10 * SECOND;
      cable = true;
      since = 0;
    } else if (cable && ++since > patience) {
      cable = false;
    }
    Tick(in - (still >> 8), hit);
  }

  void Tick(int in, bool hit) {
    ++ticks;
    if (!frozen) {
      grani_sound[head] = Encode(in);
      if (++head == GRANI_CELLS) head = 0;
      if (++recorded == LAP) recorded = 0;
    }
    for (int j = 0; j < 4; ++j) {
      if (cable) {
        if (hit) Launch(j);
        next[j] = 0;
      } else if ((next[j] -= 256) <= 0) {
        const bool first = !started[j];
        if (Launch(j)) {
          const int cloud = now[NUVOLA] >> 8;
          const uint32_t every = uint64_t(Length()) * FULL / (FULL + 2 * cloud);
          const int loose = (int64_t(cloud) * int32_t(Random() ^ 0x80000000u) >> 31) * 19661 >> 15;
          next[j] = uint64_t(every) * (FULL + loose) >> 15;
          if (first) next[j] += next[j] * j / 4; // le quattro uscite non partono in fila
          started[j] = true;
        } else {
          next[j] = 256;
        }
      }
    }
    for (int j = 0; j < 4; ++j) {
      int y = 0;
      for (int k = 0; k < VOICES; ++k) {
        Grain &g = grain[j][k];
        if (!g.left) continue;
        const uint32_t p = g.phase & 0x80000000u ? 0u - g.phase : g.phase;
        const uint32_t i = p >> 24;
        const int rise = kWindow[i];
        const int window = rise + ((kWindow[i + 1] - rise) * int(p >> 9 & 0x7fff) >> 15);
        y += (Read(g.at) * window >> 15) * g.level >> 15;
        g.phase += g.step;
        --g.left;
        switch (j) { // in mezze celle
          case 0: Advance(g.at, 2); break;
          case 1: Advance(g.at, 4); break;
          case 2: Advance(g.at, 1); break;
          default: Advance(g.at, 2 * GRANI_CELLS - 2); break;
        }
      }
      Out(j, constrain(y, -32767, 32767) * HSAPPLICATION_3V / 32767);
    }
  }

  void View() {
    DrawFigure();
    if (text_ticks > 0) DrawText();
  }
  void DrawFigure() const {
    DrawSound();
    if (text_ticks > 0 && text == TEXT_LEFT) {
      const int x = (value[PUNTO] * 127 + 50) / 100;
      for (int y = 18; y < 62; y += 3) gfxPixel(x, y);
    }
    DrawDots();
  }

  void TurnLeft(int direction) {
    value[PUNTO] = constrain(value[PUNTO] + direction * 2, 0, 100);
    Show(TEXT_LEFT);
  }
  void TurnRight(int direction) {
    int &v = value[cloud_selected ? NUVOLA : GRANA];
    v = constrain(v + direction * (cloud_selected ? 5 : 4), 0, 100);
    Show(TEXT_RIGHT);
  }
  void Freeze() {
    by_hand = !by_hand;
    Show(TEXT_FREEZE);
  }
  void Switch() {
    cloud_selected = !cloud_selected;
    Show(TEXT_RIGHT);
  }

  Saved Save() const {
    Saved s;
    for (int i = 0; i < PARAMETERS; ++i) s.value[i] = value[i];
    s.cloud = cloud_selected;
    return s;
  }
  void Restore(const Saved &s) {
    for (int i = 0; i < PARAMETERS; ++i) value[i] = min(int(s.value[i]), 100);
    cloud_selected = s.cloud & 1;
  }

private:
  static constexpr int FULL = 32768;      // corsa intera di un parametro
  static constexpr int VOICES = 3;        // grani insieme, per uscita
  static constexpr int REACH = 24000;     // quanto indietro arriva Punto, in celle
  static constexpr int LAP = 9216000;     // multiplo sia della memoria sia di due colonne dello schermo
  static constexpr int SECOND = 16667;
  static constexpr int DOTS = 40;
  static constexpr int FLIGHT = 11667;    // un granello vola per 0,7 secondi
  static constexpr int TEXT_TIME = SECOND * 5 / 2;
  enum Text { TEXT_LEFT, TEXT_RIGHT, TEXT_FREEZE };

  struct Grain {
    int at;           // dove legge, in mezze celle
    int left;         // quanti campioni mancano
    uint32_t phase, step;
    int level;
  };
  struct Dot {
    uint32_t born;
    uint16_t x, reach;
    uint8_t output;
    bool alive;
  };

  // ---- I grani

  // Lunghezza di un grano in campioni, x 256: da 10 millesimi, 50 volte tanto a fondo corsa
  static uint32_t LengthAt(int v) {
    const uint32_t octaves = uint64_t(v) * 184938u >> 15;
    const uint32_t f = octaves & 32767, i = f >> 9;
    const uint32_t up = kPower[i] + ((kPower[i + 1] - kPower[i]) * (f & 511) >> 9);
    return (uint64_t(42668u * up) << (octaves >> 15)) >> 15;
  }
  uint32_t Length() const { return LengthAt(now[GRANA] >> 8); }

  bool Launch(int j) {
    int k = 0;
    while (k < VOICES && grain[j][k].left) ++k;
    if (k == VOICES) return false;
    Grain &g = grain[j][k];
    const int cloud = now[NUVOLA] >> 8;
    const int n = (Length() + 128) >> 8;

    // Dove comincia, contando indietro da adesso. Un grano non tocca mai il punto dove si
    // registra, ne' mentre il suono scorre ne' quando e' congelato
    const int wide = int64_t(cloud * cloud) * (REACH / 2) >> 20; // in 1024esimi di cella
    int d = (now[PUNTO] >> 8) * REACH >> 15;
    d = abs(d + int(int64_t(wide) * int32_t(Random() ^ 0x80000000u) >> 41));
    if (d > REACH) d = 2 * REACH - d;
    static constexpr uint8_t kAhead[4] = {2, 4, 1, 0};  // quanto si avvicina, in mezze celle
    static constexpr uint8_t kBehind[4] = {0, 0, 1, 4}; // quanto si allontana
    const int nearest = 4 + (n * kAhead[j] + 1) / 2;
    const int farthest = min(REACH, GRANI_CELLS - 64 - n * kBehind[j] / 2);
    d = constrain(d, nearest, farthest);

    int at = head - d;
    if (at < 0) at += GRANI_CELLS;
    g.at = 2 * at;
    g.phase = 0;
    g.step = 0xffffffffu / uint32_t(n);
    const int c = cloud >> 10;
    g.level = kLevel[c] + ((kLevel[c + 1] - kLevel[c]) * (cloud & 1023) >> 10);
    g.left = n;

    if (ticks - last_dot[j] > SECOND / 20) { // sullo schermo al massimo 20 al secondo per uscita
      last_dot[j] = ticks;
      Dot &dot = dots[newest];
      dot.born = ticks;
      dot.x = d * 65535u / REACH;
      dot.reach = Random() >> 16;
      dot.output = j;
      dot.alive = true;
      newest = (newest + 1) % DOTS;
    }
    return true;
  }

  static void Advance(int &at, int by) {
    at += by;
    if (at >= 2 * GRANI_CELLS) at -= 2 * GRANI_CELLS;
  }
  static int Read(int at) {
    const int i = at >> 1, a = Decode(grani_sound[i]);
    if (!(at & 1)) return a;
    return (a + Decode(grani_sound[i + 1 == GRANI_CELLS ? 0 : i + 1])) >> 1;
  }
  static int Decode(int c) { return c < 0 ? -int(kDecode[-c]) : int(kDecode[c]); }
  // Addolcisce i picchi e trova il numero giusto in sette passi
  static int Encode(int v) {
    const int a = min(abs(v), 65534);
    int c = 0;
    for (int b = 64; b; b >>= 1)
      if (a >= kSteps[c + b]) c += b;
    return v < 0 ? -c : c;
  }
  uint32_t Random() {
    seed = seed * 1664525u + 1013904223u;
    return seed;
  }

  // ---- Lo schermo

  // Colonna 0 = adesso, colonna 127 = un secondo e mezzo fa. Ogni colonna resta attaccata al
  // suo pezzo di suono (187,5 celle), cosi' il disegno scorre senza tremolare
  void DrawSound() const {
    const int z = recorded * 2 / 375;
    for (int x = 0; x < 128; ++x) {
      if (!((x ^ z) & 1)) continue;
      int i = ((z - 1 - x) * 375 >> 1) % GRANI_CELLS;
      if (i < 0) i += GRANI_CELLS;
      int peak = 0;
      for (int k = 0; k < 27; ++k) {
        peak = max(peak, abs(int(grani_sound[i])));
        i += 7;
        if (i >= GRANI_CELLS) i -= GRANI_CELLS;
      }
      const int h = (kDecode[min(peak, 127)] * 13 + 16383) / 32767;
      gfxLine(x, 32 - h, x, 32 + h);
    }
  }

  // Ogni granello parte dal suono e vola via: B in su, C in giu', A in su a destra, D in giu' a sinistra
  void DrawDots() const {
    static constexpr int8_t kFly[4][2] = {{22, -14}, {4, -31}, {-4, 31}, {-22, 14}};
    const uint32_t clock = ticks;
    int i = newest;
    for (int n = 0; n < DOTS; ++n, i = (i + 1) % DOTS) {
      const Dot &d = dots[i];
      const uint32_t age = clock - d.born;
      if (!d.alive || age >= uint32_t(FLIGHT)) continue;
      const int u = age * 65536u / FLIGHT;
      const int rest = (65536 - u) >> 1;
      const int e = 65536 - (rest * rest >> 14);
      const int across = int64_t(kFly[d.output][0] * e) * (26214 + d.reach) >> 16;
      const int up = int64_t(kFly[d.output][1] * e) * (42598 + (d.reach * 22938u >> 16)) >> 16;
      const int x = (d.x * 127 + across + 32768) >> 16, y = 32 + ((up + 32768) >> 16);
      const int size = u < 42598 ? 2 : 1;
      Box(x - 1, y - 1, size + 2, false);
      Box(x, y, size, true);
    }
  }
  static void Box(int x, int y, int size, bool white) {
    const int left = max(x, 0), top = max(y, 0);
    const int w = min(x + size, 128) - left, h = min(y + size, 64) - top;
    if (w <= 0 || h <= 0) return;
    if (white) gfxRect(left, top, w, h);
    else graphics.clearRect(left, top, w, h);
  }

  void Show(Text what) {
    text = what;
    text_ticks = TEXT_TIME;
  }
  void DrawText() const {
    char word[10];
    const char *title = "PUNTO";
    if (text == TEXT_FREEZE) {
      title = "CONGELA";
      strcpy(word, by_hand ? "SI" : "NO");
    } else if (text == TEXT_LEFT || cloud_selected) {
      if (text == TEXT_RIGHT) title = "NUVOLA";
      WriteNumber(word, value[text == TEXT_LEFT ? PUNTO : NUVOLA]);
    } else {
      title = "GRANA";
      const uint32_t length = LengthAt((value[GRANA] * FULL + 50) / 100);
      strcpy(WriteNumber(word, (length * 60u / 256 + 500) / 1000), " MS");
    }
    Print(title, 2);
    const int left = Print(word, 10);
    gfxInvert(left - 1, 9, strlen(word) * 4 + 1, 7);
  }
  static char *WriteNumber(char *word, int n) {
    if (n >= 100) *word++ = '0' + n / 100;
    if (n >= 10) *word++ = '0' + n / 10 % 10;
    *word++ = '0' + n % 10;
    *word = 0;
    return word;
  }
  // Caratteri 3x5, piu' piccoli di quelli del modulo, al centro
  static int Print(const char *s, int y) {
    static constexpr char kLetters[] = "+-.0123456789ABCDEGHILMNOPQRSTUVZ";
    static constexpr uint16_t kGlyph[] = {
      0x05D0, 0x01C0, 0x0002, 0x7B6F, 0x2C97, 0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39AA, 0x7252,
      0x7BEF, 0x7BCE, 0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x396B, 0x5BED, 0x7497, 0x4927,
      0x5FED, 0x6B6D, 0x2B6A, 0x6BA4, 0x2B73, 0x6BAD, 0x388E, 0x7492, 0x5B6F, 0x5B6A, 0x72A7};
    const int size = strlen(s), left = 65 - 2 * size;
    graphics.clearRect(left - 2, y - 2, size * 4 + 3, 9);
    for (int c = 0; c < size; ++c) {
      const char *at = strchr(kLetters, s[c]);
      if (!at) continue;
      const int bits = kGlyph[at - kLetters];
      for (int p = 0; p < 15; ++p)
        if (bits >> (14 - p) & 1) gfxPixel(left + c * 4 + p % 3, y + p / 3);
    }
    return left;
  }

  // Da numero salvato a suono, 32767 = 3 V
  static constexpr uint16_t kDecode[128] = {
      0, 6, 12, 18, 25, 31, 38, 46, 54, 62, 70, 79, 88, 98, 108, 119, 130, 141, 153, 166, 179,
      193, 207, 222, 238, 254, 271, 289, 308, 327, 348, 369, 391, 414, 439, 464, 490, 518, 547,
      577, 608, 641, 676, 712, 749, 788, 829, 872, 916, 963, 1012, 1063, 1116, 1171, 1229, 1290,
      1353, 1419, 1489, 1561, 1636, 1715, 1797, 1883, 1973, 2067, 2165, 2267, 2374, 2486, 2602,
      2724, 2851, 2984, 3123, 3268, 3420, 3578, 3744, 3917, 4097, 4286, 4483, 4689, 4904, 5128,
      5363, 5608, 5864, 6131, 6411, 6703, 7007, 7326, 7659, 8006, 8369, 8748, 9145, 9558, 9991,
      10442, 10914, 11407, 11922, 12460, 13021, 13608, 14221, 14862, 15531, 16230, 16960, 17722,
      18519, 19351, 20221, 21129, 22078, 23069, 24104, 25186, 26315, 27495, 28728, 30016, 31362,
      32767,
  };
  // Il suono piu' piccolo che diventa ogni numero, picchi addolciti compresi
  static constexpr uint16_t kSteps[128] = {
      0, 3, 9, 15, 22, 28, 35, 43, 50, 58, 67, 75, 84, 94, 104, 114, 125, 136, 148, 160, 173, 187,
      201, 215, 231, 247, 263, 281, 299, 318, 338, 359, 380, 403, 427, 452, 477, 505, 533, 562,
      593, 625, 659, 694, 731, 769, 809, 851, 895, 940, 988, 1038, 1090, 1144, 1201, 1261, 1323,
      1387, 1455, 1526, 1600, 1677, 1758, 1842, 1930, 2022, 2119, 2219, 2324, 2434, 2549, 2669,
      2794, 2925, 3063, 3206, 3356, 3512, 3676, 3848, 4027, 4214, 4410, 4615, 4830, 5055, 5290,
      5537, 5795, 6065, 6348, 6645, 6957, 7283, 7626, 7986, 8363, 8760, 9178, 9617, 10079, 10566,
      11080, 11623, 12196, 12803, 13445, 14127, 14852, 15624, 16449, 17331, 18278, 19297, 20400,
      21597, 22903, 24340, 25930, 27707, 29718, 32028, 34736, 37999, 42097, 47596, 55956, 65535,
  };
  // Meta' della forma di un grano: sale piano, l'altra meta' e' uguale
  static constexpr uint16_t kWindow[130] = {
      0, 5, 20, 44, 79, 123, 177, 241, 315, 398, 491, 593, 705, 827, 958, 1098, 1247, 1406, 1573,
      1749, 1935, 2128, 2331, 2542, 2761, 2989, 3224, 3468, 3719, 3978, 4244, 4518, 4799, 5086,
      5381, 5682, 5990, 6304, 6624, 6950, 7281, 7618, 7961, 8308, 8660, 9017, 9379, 9744, 10114,
      10487, 10864, 11244, 11628, 12014, 12403, 12794, 13187, 13583, 13980, 14378, 14778, 15178,
      15580, 15981, 16383, 16786, 17187, 17589, 17989, 18389, 18787, 19184, 19580, 19973, 20364,
      20753, 21139, 21523, 21903, 22280, 22653, 23023, 23388, 23750, 24107, 24459, 24806, 25149,
      25486, 25817, 26143, 26463, 26777, 27085, 27386, 27681, 27968, 28249, 28523, 28789, 29048,
      29299, 29543, 29778, 30006, 30225, 30436, 30639, 30832, 31018, 31194, 31361, 31520, 31669,
      31809, 31940, 32062, 32174, 32276, 32369, 32452, 32526, 32590, 32644, 32688, 32723, 32747,
      32762, 32767, 32767,
  };
  // 2 alla i/64, x 32768
  static constexpr uint32_t kPower[65] = {
      32768, 33125, 33486, 33850, 34219, 34591, 34968, 35349, 35734, 36123, 36516, 36914, 37316,
      37722, 38133, 38548, 38968, 39392, 39821, 40255, 40693, 41136, 41584, 42037, 42495, 42958,
      43425, 43898, 44376, 44859, 45348, 45842, 46341, 46846, 47356, 47871, 48393, 48920, 49452,
      49991, 50535, 51085, 51642, 52204, 52773, 53347, 53928, 54515, 55109, 55709, 56316, 56929,
      57549, 58176, 58809, 59449, 60097, 60751, 61413, 62081, 62757, 63441, 64132, 64830, 65536,
  };
  // Con tanti grani insieme ognuno suona un po' piu' piano
  static constexpr uint16_t kLevel[34] = {
      32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767,
      32767, 32767, 32767, 32767, 32069, 31406, 30775, 30174, 29601, 29053, 28530, 28028, 27548,
      27087, 26645, 26220, 25810, 25416, 25036, 24670, 24670,
  };

  int value[PARAMETERS] = {20, 60, 50};
  bool cloud_selected = false;
  volatile bool by_hand = false;

  int now[PARAMETERS] = {6554 << 8, 19661 << 8, 16384 << 8};
  int still = 0;
  bool frozen = false;
  bool cable = false;
  int since = 0, patience = 0;

  int head = 0;
  volatile int recorded = 0;
  Grain grain[4][VOICES] = {};
  int next[4] = {0, 0, 0, 0};
  bool started[4] = {false, false, false, false};
  uint32_t seed = 99;
  volatile uint32_t ticks = 0;
  uint32_t last_dot[4] = {0, 0, 0, 0};
  Dot dots[DOTS] = {};
  volatile int newest = 0;

  volatile int text = TEXT_LEFT;
  volatile int text_ticks = 0;
};

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr uint16_t Grani::kDecode[];
constexpr uint16_t Grani::kSteps[];
constexpr uint16_t Grani::kWindow[];
constexpr uint32_t Grani::kPower[];
constexpr uint16_t Grani::kLevel[];

Grani grani_instance;

void GRANI_init() { grani_instance.BaseStart(); }
static constexpr size_t GRANI_storageSize() { return sizeof(Grani::Saved); }
static size_t GRANI_save(void *storage) {
  const Grani::Saved s = grani_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t GRANI_restore(const void *storage) {
  Grani::Saved s;
  memcpy(&s, storage, sizeof(s));
  grani_instance.Restore(s);
  return sizeof(s);
}
void GRANI_isr() { grani_instance.BaseController(); }
void GRANI_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) grani_instance.Resume();
}
void GRANI_loop() {}
void GRANI_menu() { grani_instance.BaseView(); }
void GRANI_screensaver() { grani_instance.DrawFigure(); }

void GRANI_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_L) grani_instance.Freeze();
  if (event.control == OC::CONTROL_BUTTON_R) grani_instance.Switch();
}
void GRANI_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) grani_instance.TurnLeft(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) grani_instance.TurnRight(event.value);
}

#endif // ENABLE_APP_GRANI
