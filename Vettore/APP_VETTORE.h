// Vettore: oscillatore vector, app a tutto schermo per O_C Phazerville (T32)
//
//   Quattro lettere negli angoli, A B C D: ognuna e' un'onda, con la sua ottava.
//   Una pallina gira per lo schermo senza fermarsi: vicino a una lettera si sente lei,
//   in mezzo suonano tutte. Attorno alla pallina gira una luna, ed e' lei che si sente.
//   Percorso = cerchio, otto, lettere, rimbalzo, a caso
//   Tempo    = quanto dura un giro, da 30 millesimi a 21 secondi
//   Luna     = quanto e' lontana dalla pallina (a 0 sparisce, e suona la pallina)
//   Giri     = quante volte gira a ogni giro della pallina, da 1 a 32
//   Onda A, B, C, D = una delle dieci onde per ogni lettera
//   A = il suono    B = lo stesso, con la pallina in ritardo
//   C = posizione della luna, orizzontale (destra in su)    D = verticale (alto in su), +-3 V
//   TR1 = la pallina riparte, o cambia strada   TR2 = sync
//   CV1 = intonazione (1 V/oct)   CV2 = sposta la pallina a destra   CV3 = in alto
//   CV4 = piu' veloce             (6 V = tutta la corsa)
//   Encoder sinistro = quale parametro   (premi: lancia la pallina a mano)
//   Encoder destro   = il suo valore
//   Pulsanti su e giu' = ottava: della lettera scelta, oppure di tutte con gli altri parametri
//   Le scritte si vedono solo quando tocchi un comando.
//
// Per attivarla: -DENABLE_APP_VETTORE in platformio.ini e in OC_apps.cpp
//   #include "APP_VETTORE.h"
//   DECLARE_APP('V','T', "Vettore", VETTORE),

#ifdef ENABLE_APP_VETTORE

#include "HSApplication.h"
#include "tideslite.h"
#include "APP_VETTORE_ONDE.h"

class Vettore : public HSApplication {
public:
  enum { PERCORSO, TEMPO, LUNA, GIRI, ONDA_A, ONDA_B, ONDA_C, ONDA_D, PARAMETERS };
  enum { CERCHIO, OTTO, LETTERE, RIMBALZO, A_CASO, PATHS };

  struct Saved {
    uint8_t path;       // e nei quattro bit alti il parametro scelto
    uint8_t tempo;
    uint8_t moon;
    uint8_t turns;
    uint8_t waves[2];   // quattro bit per lettera
    uint8_t octaves[2]; // quattro bit per lettera, da 0 a 4 (2 = nessuno spostamento)
    uint8_t octave;
  };

  void Start() {}
  void Resume() {}

  void Controller() {
    if (text_ticks > 0) --text_ticks;
    ++ticks;

    // Un filo di inerzia toglie il fruscio dell'ingresso; arriva in circa 1 ms
    const int target = constrain((octave + 1) * 1536 + In(0), 0, PITCH_MAX) << 8;
    pitch += (target - pitch) / 4;
    if (Clock(1)) phase = 0;
    if (Clock(0)) {
      seed += ticks; // il momento del trigger rende il caso davvero diverso ogni volta
      Launch();
    } else if (by_hand) {
      by_hand = false;
      seed += ticks;
      Launch();
    }
    Tick(ComputePhaseIncrement((pitch + 128) >> 8));
  }

  void LaunchByHand() { by_hand = true; }

  // Cerchio, Otto e Lettere ripartono da capo; Rimbalzo e A caso prendono un'altra strada
  void Launch() {
    lap = 0;
    run = value[PERCORSO];
    if (run == RIMBALZO) {
      const uint32_t angle = Random();
      const int reach = (ONE / 5) * 13 + int(Random() >> 8); // da 2,6 a 3,6 schermi a giro
      leg[0] = ball_x;
      leg[1] = ball_y;
      leg[2] = int64_t(Sine(angle + QUARTER)) * reach >> 23;
      leg[3] = int64_t(Sine(angle)) * reach >> 23;
    }
    if (run == A_CASO) NextLetter();
  }

  void Tick(uint32_t increment) {
    if (countdown-- <= 0) {
      countdown = BLOCK - 1;
      Move();
      ChooseTables(increment);
    }
    // Un solo contatore, lungo quattro giri: le ottave restano agganciate tra loro
    phase += increment >> 2;
    int a = 0, b = 0;
    for (int i = 0; i < 4; ++i) {
      const uint32_t p = phase << shift[i];
      const int bits = table_bits[i];
      const uint32_t at = p >> (32 - bits), next = (at + 1) & ((1u << bits) - 1);
      const int frac = (p << bits) >> 17;
      const int v0 = table[i][at];
      const int v = v0 + ((table[i][next] - v0) * frac >> 15);
      a += v * near_ball[i];
      b += v * near_echo[i];
    }
    Out(0, ToCV(a >> 15));
    Out(1, ToCV(b >> 15));
  }

  void View() {
    DrawLetters();
    if (text_ticks > 0 && text == TEXT_VALUE) DrawPreview();
    DrawBall();
    if (text_ticks > 0) DrawText();
  }
  void DrawFigure() const {
    DrawLetters();
    DrawBall();
  }

  void TurnParameter(int direction) {
    parameter = (parameter + (direction > 0 ? 1 : PARAMETERS - 1)) % PARAMETERS;
    Show(TEXT_VALUE);
  }
  void TurnValue(int direction) {
    const int p = parameter, step = p == TEMPO || p == LUNA ? 2 : 1;
    value[p] = constrain(value[p] + (direction > 0 ? step : -step), Lowest(p), Highest(p));
    Show(TEXT_VALUE);
  }
  void ShiftOctave(int direction) {
    if (parameter >= ONDA_A) {
      const int i = parameter - ONDA_A;
      own_octave[i] = constrain(own_octave[i] + direction, -2, 2);
    } else {
      octave = constrain(octave + direction, 0, 6);
    }
    Show(TEXT_OCTAVE);
  }

  Saved Save() const {
    Saved s;
    s.path = value[PERCORSO] | parameter << 4;
    s.tempo = value[TEMPO];
    s.moon = value[LUNA];
    s.turns = value[GIRI];
    for (int i = 0; i < 2; ++i) {
      s.waves[i] = value[ONDA_A + 2 * i] | value[ONDA_B + 2 * i] << 4;
      s.octaves[i] = (own_octave[2 * i] + 2) | (own_octave[2 * i + 1] + 2) << 4;
    }
    s.octave = octave;
    return s;
  }
  void Restore(const Saved &s) {
    value[PERCORSO] = min(s.path & 15, Highest(PERCORSO));
    parameter = (s.path >> 4) % PARAMETERS;
    value[TEMPO] = min(int(s.tempo), Highest(TEMPO));
    value[LUNA] = min(int(s.moon), Highest(LUNA));
    value[GIRI] = constrain(int(s.turns), Lowest(GIRI), Highest(GIRI));
    for (int i = 0; i < 4; ++i) {
      const int down = i & 1 ? 4 : 0;
      value[ONDA_A + i] = min(s.waves[i / 2] >> down & 15, Highest(ONDA_A));
      own_octave[i] = min(s.octaves[i / 2] >> down & 15, 4) - 2;
    }
    octave = min(int(s.octave), 6);
  }

private:
  static constexpr int ONE = 1 << 24;             // lo schermo intero: posizioni da 0 a 1
  static constexpr int FULL = 32768;              // corsa intera di un parametro
  static constexpr uint32_t QUARTER = 1u << 30;   // un quarto di giro
  static constexpr int BLOCK = 8;                 // la pallina si muove una volta ogni 8 campioni
  static constexpr int PITCH_MAX = 9 * 1536;
  static constexpr uint32_t TOP = 2010004494u;    // 7800 Hz, come passo della fase
  static constexpr uint32_t FASTEST = 68718102u;  // giro di 30 millesimi, per blocco
  static constexpr int ROWS = 28;                 // altezza delle lettere
  static constexpr int LETTER = 26;               // larghezza delle lettere
  static constexpr int TEXT_TIME = 16667 * 5 / 2; // 2,5 secondi
  enum Text { TEXT_VALUE, TEXT_OCTAVE };

  static int Lowest(int p) { return p == GIRI ? 1 : 0; }
  static int Highest(int p) {
    return p == PERCORSO ? PATHS - 1 : p == TEMPO || p == LUNA ? 100 : p == GIRI ? 32 : 9;
  }

  // ---- La pallina

  void Move() {
    if (run != value[PERCORSO]) Launch();
    const uint32_t step = LapStep();
    const uint32_t before = lap;
    lap += step;
    if (lap < before) { // giro finito: ne comincia un altro, senza fermarsi
      if (run == RIMBALZO) {
        leg[0] = (leg[0] + leg[2]) & (2 * ONE - 1);
        leg[1] = (leg[1] + leg[3]) & (2 * ONE - 1);
      }
      if (run == A_CASO) {
        ball_x = leg[4];
        ball_y = leg[5];
        NextLetter();
      }
    }
    int x, y;
    Where(run, lap, x, y);
    ball_x = x;
    ball_y = y;

    // 6 V spostano la pallina da un bordo all'altro
    x = constrain(x + In(1) * 1821, 0, ONE);
    y = constrain(y - In(2) * 1821, 0, ONE);
    shown_x += int64_t(x - shown_x) * 18874 >> 16;
    shown_y += int64_t(y - shown_y) * 18874 >> 16;

    // L'uscita B segue in ritardo, di piu' quando il giro e' lungo
    const uint32_t blocks = (uint64_t(1) << 40) / step;               // blocchi in un giro, x 256
    const int follow = 0xffffffffu / (2133 + uint32_t(uint64_t(blocks) * 7864 >> 16));
    echo_x += int64_t(shown_x - echo_x) * follow >> 24;
    echo_y += int64_t(shown_y - echo_y) * follow >> 24;

    // Il suono lo fa la luna; quella dell'uscita B e' un quarto di giro piu' indietro
    const uint32_t turn = lap * uint32_t(value[GIRI]);
    Moon(shown_x, shown_y, turn, x, y);
    moon_x = x;
    moon_y = y;
    Share(x, y, near_ball);
    Out(2, ((x >> 9) - 16384) * HSAPPLICATION_3V / 16384);
    Out(3, (16384 - (y >> 9)) * HSAPPLICATION_3V / 16384);
    Moon(echo_x, echo_y, turn - QUARTER, x, y);
    Share(x, y, near_echo);
  }

  // Dov'e' la luna: tonda sullo schermo, fino a 26 pixel dalla pallina. Ai bordi rimbalza indietro
  void Moon(int x, int y, uint32_t turn, int &moon_x, int &moon_y) const {
    const int far = value[LUNA];
    moon_x = Mirror(x + int(int64_t(Sine(turn + QUARTER)) * (far * 74565) >> 24));
    moon_y = Mirror(y + int(int64_t(Sine(turn)) * (far * 164607) >> 24));
  }
  static int Mirror(int z) { return z < 0 ? -z : z > ONE ? 2 * ONE - z : z; }

  // Quanto avanza il giro a ogni blocco
  uint32_t LapStep() {
    const int v = (value[TEMPO] * FULL + 50) / 100 - In(3) * 32 / 9; // piu' tensione, piu' veloce
    return Slower(FASTEST, constrain(v, 0, FULL));
  }
  // Divide per 700 alla v: 700 = 2 alla 9,4512
  static uint32_t Slower(uint32_t x, int v) {
    const uint32_t octaves = uint32_t(v) * 38712u >> 12;              // x 32768
    const uint32_t f = 32768 - (octaves & 32767);                     // da 0 a 1 ottava in su, dopo averne tolta una intera
    const int i = f >> 9, r = f & 511;
    const uint32_t up = kPower[i] + ((kPower[min(i + 1, 64)] - kPower[i]) * r >> 9);
    return uint64_t(x) * up >> (16 + (octaves >> 15));
  }

  void Where(int path, uint32_t u, int &x, int &y) const {
    switch (path) {
      case CERCHIO: {
        const uint32_t p = u + 0xA0000000u; // comincia vicino alla A
        x = ONE / 2 + Sine(p + QUARTER);
        y = ONE / 2 + Sine(p);
        break;
      }
      case OTTO: {
        const uint32_t p = u + 0xE0000000u;
        x = Wide(Sine(p));
        y = Wide(Sine(p << 1));
        break;
      }
      case LETTERE: {
        const int t = (u << 2) >> 8;
        switch (u >> 30) {
          case 0: x = t; y = 0; break;
          case 1: x = ONE; y = t; break;
          case 2: x = ONE - t; y = ONE; break;
          default: x = 0; y = ONE - t; break;
        }
        break;
      }
      case RIMBALZO:
        x = Bounce(leg[0] + int(int64_t(leg[2]) * u >> 32));
        y = Bounce(leg[1] + int(int64_t(leg[3]) * u >> 32));
        break;
      default: {
        const int t = u >> 8, v = ONE - t;
        const int vv = int64_t(v) * v >> 24, tv = int64_t(t) * v >> 23, tt = int64_t(t) * t >> 24;
        x = (int64_t(vv) * leg[0] + int64_t(tv) * random_x + int64_t(tt) * leg[4]) >> 24;
        y = (int64_t(vv) * leg[1] + int64_t(tv) * random_y + int64_t(tt) * leg[5]) >> 24;
        x = constrain(x, 0, ONE);
        y = constrain(y, 0, ONE);
      }
    }
  }
  // L'otto arriva fino alle lettere: seno di 1,9 volte l'onda
  static int Wide(int wave) { return ONE / 2 + Sine(uint32_t(int64_t(wave) * 1268334 >> 13)); }
  static int Bounce(int z) {
    z &= 2 * ONE - 1;
    return z > ONE ? 2 * ONE - z : z;
  }
  // A caso: ogni tratto va verso un'altra lettera, mai quella dov'e' gia'
  void NextLetter() {
    const int here = (ball_x > ONE / 2 ? 1 : 0) + (ball_y > ONE / 2 ? 2 : 0);
    const int to = (here + 1 + int(uint64_t(Random()) * 3 >> 32)) & 3;
    leg[0] = ball_x;
    leg[1] = ball_y;
    random_x = Random() >> 8;
    random_y = Random() >> 8;
    const int off_x = Aside();
    const int off_y = Aside();
    leg[4] = to & 1 ? ONE - off_x : off_x;
    leg[5] = to & 2 ? ONE - off_y : off_y;
  }
  int Aside() {
    const uint32_t a = Random(), b = Random();
    return (uint64_t(a) * b >> 32) * 3690987 >> 32; // fino a 0,22
  }
  uint32_t Random() {
    seed = seed * 1664525u + 1013904223u;
    return seed;
  }

  // ---- Il suono

  // Quanto si sente ogni lettera. Al quadrato: da vicino comanda lei
  static void Share(int x, int y, int *share) {
    const int right = Pull(x >> 9), low = Pull(y >> 9);
    const int left = FULL - right, high = FULL - low;
    share[0] = left * high >> 15;
    share[1] = right * high >> 15;
    share[2] = left * low >> 15;
    share[3] = right * low >> 15;
  }
  static int Pull(int x) {
    const uint32_t a = x * x, b = (FULL - x) * (FULL - x);
    return min(uint32_t(FULL), a / ((a + b) >> 15));
  }

  // Per ogni lettera la versione dell'onda che non supera il limite del modulo
  void ChooseTables(uint32_t increment) {
    for (int i = 0; i < 4; ++i) {
      int up = own_octave[i];
      while (up > 0 && (uint64_t(increment) << up) > TOP) --up;
      const uint32_t step = up >= 0 ? increment << up : increment >> -up;
      int l = level[i];
      while (l < 7 && uint64_t(step) * Harmonics(l) > TOP) ++l;
      // Un po' di gioco, cosi' una nota sul confine non salta avanti e indietro
      while (l > 0 && uint64_t(step) * Harmonics(l - 1) < TOP - TOP / 64) --l;
      level[i] = l;
      const int wave = value[ONDA_A + i];
      shift[i] = up + 2;
      const uint32_t at = kVettoreAt[wave][l];
      table[i] = kVettoreWaves + at;
      table_bits[i] = at == 0 ? 9 : l < 3 ? 9 : l < 5 ? 8 : 7; // la prima tabella e' la sinusoide
    }
  }
  static uint32_t Harmonics(int l) { return (256u >> l) - 1; }

  // Da -1/2 a 1/2, x 2^24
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

  // ---- Lo schermo

  void DrawLetters() const {
    for (int i = 0; i < 4; ++i) {
      const int left = i & 1 ? 127 - LETTER : 1, top = i & 2 ? 63 - ROWS : 1;
      for (int y = 0; y < ROWS; ++y) {
        const uint32_t row = kLetter[i][y];
        for (int x = 0; x < LETTER; ++x) {
          if (!(row >> x & 1)) continue;
          const int from = x;
          while (x < LETTER - 1 && (row >> (x + 1) & 1)) ++x;
          gfxLine(left + from, top + y, left + x, top + y);
        }
      }
    }
  }
  static int ScreenX(int x) { return 5 + ((x >> 8) * 117 + 32768) / 65536; }
  static int ScreenY(int y) { return 5 + ((y >> 8) * 53 + 32768) / 65536; }

  // Sempre bianca, con un filo nero intorno: si vede anche sopra le lettere
  void DrawBall() const {
    static constexpr int8_t kRim[6] = {5, 4, 4, 4, 3, 0}, kBall[4] = {3, 3, 2, 1},
                            kMoonRim[4] = {3, 2, 2, 0};
    const int cx = ScreenX(shown_x), cy = ScreenY(shown_y);
    for (int y = -5; y <= 5; ++y) graphics.clearRect(cx - kRim[abs(y)], cy + y, 2 * kRim[abs(y)] + 1, 1);
    for (int y = -3; y <= 3; ++y) gfxLine(cx - kBall[abs(y)], cy + y, cx + kBall[abs(y)], cy + y);
    if (value[LUNA]) {
      const int mx = ScreenX(moon_x), my = ScreenY(moon_y);
      for (int y = -3; y <= 3; ++y) graphics.clearRect(mx - kMoonRim[abs(y)], my + y, 2 * kMoonRim[abs(y)] + 1, 1);
      gfxRect(mx - 1, my - 1, 3, 3);
    }
  }

  // Mentre scegli: il disegno del percorso o dell'onda
  void DrawPreview() const {
    if (parameter == PERCORSO && value[PERCORSO] <= LETTERE) {
      for (int k = 0; k < 72; ++k) {
        int x, y;
        Where(value[PERCORSO], uint32_t((uint64_t(k) << 32) / 72), x, y);
        gfxInvert(ScreenX(x), ScreenY(y), 1, 1);
      }
    }
    if ((parameter == LUNA || parameter == GIRI) && value[PERCORSO] <= LETTERE) {
      const int dots = 60 + 14 * value[GIRI];
      for (int k = 0; k < dots; ++k) {
        const uint32_t u = (uint64_t(k) << 32) / dots;
        int x, y;
        Where(value[PERCORSO], u, x, y);
        Moon(x, y, u * uint32_t(value[GIRI]), x, y);
        gfxPixel(ScreenX(x), ScreenY(y));
      }
    }
    if (parameter >= ONDA_A) {
      const int16_t *wave = kVettoreWaves + kVettoreAt[value[parameter]][2];
      int last = 0;
      for (int x = 0; x <= 48; ++x) {
        const int y = 35 - ((wave[((x * 512 + 24) / 48) & 511] * 10 + 16383 + 327670) / 32767 - 10);
        if (x) gfxLine(39 + x, last, 40 + x, y);
        last = y;
      }
    }
  }

  void Show(Text what) {
    text = what;
    text_ticks = TEXT_TIME;
  }

  void DrawText() const {
    static constexpr const char *kPath[PATHS] = {"CERCHIO", "OTTO", "LETTERE", "RIMBALZO", "A CASO"};
    static constexpr const char *kWave[10] = {"SINE", "TRIANGOLO", "SEGA", "QUADRA", "ORBITA",
                                              "SPIGOLO", "NERVO", "ORGANO", "GOLA", "VETRO"};
    const int p = parameter, letter = p - ONDA_A;
    char title[10], word[10];
    const char *shown = word;
    if (text == TEXT_OCTAVE) {
      strcpy(title, "OTTAVA");
      if (letter >= 0) {
        AddLetter(title, letter);
        const int n = own_octave[letter];
        char *c = word;
        if (n) *c++ = n > 0 ? '+' : '-';
        *c++ = '0' + abs(n);
        *c = 0;
      } else {
        word[0] = 'C';
        word[1] = '0' + octave;
        word[2] = 0;
      }
    } else if (p == PERCORSO) {
      strcpy(title, "PERCORSO");
      shown = kPath[value[p]];
    } else if (p == TEMPO) {
      strcpy(title, "TEMPO");
      WriteTime(word);
    } else if (p == LUNA || p == GIRI) {
      strcpy(title, p == LUNA ? "LUNA" : "GIRI");
      WriteNumber(word, value[p]);
    } else {
      strcpy(title, "ONDA");
      AddLetter(title, letter);
      shown = kWave[value[p]];
    }
    Print(title, 2);
    const int left = Print(shown, 10);
    gfxInvert(left - 1, 9, strlen(shown) * 4 + 1, 7);
  }
  static void AddLetter(char *word, int letter) {
    char *end = word + strlen(word);
    end[0] = ' ';
    end[1] = 'A' + letter;
    end[2] = 0;
  }
  static void WriteNumber(char *word, int n) {
    if (n >= 100) *word++ = '0' + n / 100;
    if (n >= 10) *word++ = '0' + n / 10 % 10;
    *word++ = '0' + n % 10;
    *word = 0;
  }
  void WriteTime(char *word) const {
    const uint32_t step = Slower(FASTEST, (value[TEMPO] * FULL + 50) / 100);
    // millesimi in un giro: blocchi per giro, 0,48 ms l'uno
    const int ms = ((uint64_t(1) << 32) * 480 / step + 500) / 1000;
    int n = ms;
    const bool seconds = ms >= 1000;
    if (seconds) n = (ms + 50) / 100;
    char digits[6];
    int count = 0;
    do {
      digits[count++] = '0' + n % 10;
      n /= 10;
    } while (n);
    while (count) {
      if (seconds && count == 1) *word++ = '.';
      *word++ = digits[--count];
    }
    *word++ = ' ';
    if (!seconds) *word++ = 'M';
    *word++ = 'S';
    *word = 0;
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

  // 2 alla i/64, x 32768
  static constexpr uint32_t kPower[65] = {
      32768, 33125, 33486, 33850, 34219, 34591, 34968, 35349, 35734, 36123, 36516, 36914, 37316,
      37722, 38133, 38548, 38968, 39392, 39821, 40255, 40693, 41136, 41584, 42037, 42495, 42958,
      43425, 43898, 44376, 44859, 45348, 45842, 46341, 46846, 47356, 47871, 48393, 48920, 49452,
      49991, 50535, 51085, 51642, 52204, 52773, 53347, 53928, 54515, 55109, 55709, 56316, 56929,
      57549, 58176, 58809, 59449, 60097, 60751, 61413, 62081, 62757, 63441, 64132, 64830, 65536};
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
  static constexpr uint32_t kLetter[4][ROWS] = {
      {0xfc00, 0x1fe00, 0x1fe00, 0x3ff00, 0x3ff00, 0x3ff00, 0x7ff80, 0x7ff80, 0x7ff80, 0xfffc0,
       0xfffc0, 0x1fffe0, 0x1fffe0, 0x1fcfe0, 0x3fcff0, 0x3fcff0, 0x3ffff0, 0x7ffff8, 0x7ffff8, 0x7ffff8,
       0xfffffc, 0xfffffc, 0xfe01fc, 0x1fe01fe, 0x1fe01fe, 0x1fc00fe, 0x3fc00ff, 0x3f8007f},
      {0x3fff8, 0xffffc, 0x1ffffc, 0x3ffffc, 0x7ffffc, 0x7f81fc, 0x7f01fc, 0x7f01fc, 0x7f01fc, 0x7ffffc,
       0x3ffffc, 0x1ffffc, 0xffffc, 0x7fffc, 0x1ffffc, 0x7ffffc, 0xfffffc, 0x1fffffc, 0x1fffffc, 0x3fc01fc,
       0x3f801fc, 0x3f801fc, 0x3fc01fc, 0x1fffffc, 0xfffffc, 0x7ffffc, 0x3ffffc, 0xffffc},
      {0x1fe00, 0x7ff80, 0x1fffc0, 0x3fffe0, 0x7ffff0, 0xfffff8, 0xff03fc, 0x1fe01fc, 0x1fc01fe, 0x1f800fe,
       0xff, 0x7f, 0x7f, 0x7f, 0x7f, 0x7f, 0x7f, 0xff, 0x1f800fe, 0x1fc01fe,
       0x1fe01fc, 0xff03fc, 0xfffff8, 0x7ffff0, 0x3fffe0, 0x1fffc0, 0x7ff80, 0x1fe00},
      {0x7ffc, 0x1fffc, 0x7fffc, 0x1ffffc, 0x3ffffc, 0x7ffffc, 0x7fc1fc, 0xff01fc, 0x1fe01fc, 0x1fc01fc,
       0x1fc01fc, 0x3fc01fc, 0x3f801fc, 0x3f801fc, 0x3f801fc, 0x3f801fc, 0x3fc01fc, 0x1fc01fc, 0x1fc01fc, 0x1fe01fc,
       0xff01fc, 0x7fc1fc, 0x7ffffc, 0x3ffffc, 0x1ffffc, 0x7fffc, 0x1fffc, 0x7ffc},
  };

  int value[PARAMETERS] = {A_CASO, 45, 50, 5, 0, 2, 9, 8};
  int own_octave[4] = {-1, 0, 0, 1};
  int parameter = 0;
  int octave = 2;

  uint32_t phase = 0;
  int pitch = 3 * 1536 << 8;
  const int16_t *table[4] = {kVettoreWaves, kVettoreWaves, kVettoreWaves, kVettoreWaves};
  int table_bits[4] = {9, 9, 9, 9};
  int shift[4] = {2, 2, 2, 2};
  int level[4] = {7, 7, 7, 7};
  int near_ball[4] = {FULL, 0, 0, 0};
  int near_echo[4] = {FULL, 0, 0, 0};

  int countdown = 0;
  int run = -1; // al primo passo la pallina parte da sola
  uint32_t lap = 0;
  int leg[6] = {0, 0, 0, 0, 0, 0};
  int random_x = 0, random_y = 0;
  int ball_x = ONE / 100 * 3, ball_y = ONE / 100 * 3;
  volatile int shown_x = ONE / 100 * 3, shown_y = ONE / 100 * 3;
  volatile int moon_x = ONE / 100 * 3, moon_y = ONE / 100 * 3;
  int echo_x = ONE / 100 * 3, echo_y = ONE / 100 * 3;
  uint32_t seed = 4321, ticks = 0;
  volatile bool by_hand = false;

  volatile int text = TEXT_VALUE;
  volatile int text_ticks = 0;
};

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr uint32_t Vettore::kPower[];
constexpr int16_t Vettore::kQuarterSine[];
constexpr uint32_t Vettore::kLetter[][Vettore::ROWS];

Vettore vettore_instance;

void VETTORE_init() { vettore_instance.BaseStart(); }
static constexpr size_t VETTORE_storageSize() { return sizeof(Vettore::Saved); }
static size_t VETTORE_save(void *storage) {
  const Vettore::Saved s = vettore_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t VETTORE_restore(const void *storage) {
  Vettore::Saved s;
  memcpy(&s, storage, sizeof(s));
  vettore_instance.Restore(s);
  return sizeof(s);
}
void VETTORE_isr() { vettore_instance.BaseController(); }
void VETTORE_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) vettore_instance.Resume();
}
void VETTORE_loop() {}
void VETTORE_menu() { vettore_instance.BaseView(); }
void VETTORE_screensaver() { vettore_instance.DrawFigure(); }

void VETTORE_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_L) vettore_instance.LaunchByHand();
  if (event.control == OC::CONTROL_BUTTON_UP) vettore_instance.ShiftOctave(1);
  if (event.control == OC::CONTROL_BUTTON_DOWN) vettore_instance.ShiftOctave(-1);
}
void VETTORE_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) vettore_instance.TurnParameter(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) vettore_instance.TurnValue(event.value);
}

#endif // ENABLE_APP_VETTORE
