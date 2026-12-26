// Pentacolo: sequencer generativo a quattro voci, app a tutto schermo per O_C Phazerville (T32)
//
//   Ogni punta della stella e' una nota. Quando una nota suona, dalla sua punta
//   parte una retta che segue il lato della stella e taglia tutto lo schermo.
//   TR1, TR2, TR3, TR4 = ogni trigger porta la sua voce alla punta dopo
//   CV1 = un gate sopra 2 V riporta ogni voce alla sua prima punta
//   CV2 = si somma a Chaos (6 V = 100%, una tensione negativa lo abbassa)
//   A, B, C, D = le note delle quattro voci, 1 V per ottava, C1 = 0 V, da C1 a B4
//   Encoder sinistro = quale parametro (Chaos, Blood, Forma)
//   Encoder destro   = il suo valore   (premi: note nuove)
//     Chaos = probabilita' che la nota cambi quando una voce la suona
//     Blood = la scala
//     Forma = la figura: il Pentacolo ha 5 note, le altre 12
//   Le scritte si vedono solo quando giri un encoder.
//
// Per attivarla: -DENABLE_APP_PENTACOLO in platformio.ini e in OC_apps.cpp
//   #include "APP_PENTACOLO.h"
//   DECLARE_APP('P','5', "Pentacolo", PENTACOLO),

#ifdef ENABLE_APP_PENTACOLO

#include "HSApplication.h"

class Pentacolo : public HSApplication {
public:
  static constexpr int VOICES = 4;
  static constexpr int NOTES = 12;
  static constexpr int SHAPES = 4;
  static constexpr int SCALES = 8;
  static constexpr int RANGE = 48; // semitoni, da C1 a B4

  struct Saved {
    uint8_t note[NOTES];
    uint8_t chaos, blood, shape;
  };

  void Start() {
    for (int v = 0; v < VOICES; ++v) {
      position[v] = FirstNote(v);
      ray_age[v] = RAY_END;
      since_trigger[v] = JUST_PLAYED;
    }
  }
  void Resume() {}

  void Controller() {
    if (text_ticks > 0) --text_ticks;

    // Gate di reset su CV1, con isteresi
    const int cv = In(0);
    const bool reset = !gate && cv > 2 * VOLT;
    if (reset) gate = true;
    else if (cv < VOLT) gate = false;

    for (int v = 0; v < VOICES; ++v) {
      const bool trigger = Clock(v);
      if (ray_age[v] < RAY_END) ++ray_age[v];
      if (since_trigger[v] < JUST_PLAYED) ++since_trigger[v];

      bool play = trigger;
      if (reset) {
        // Reset appena dopo il trigger: vale per la nota appena partita.
        // Altrimenti la prima punta suona con il prossimo trigger.
        const bool late = since_trigger[v] < JUST_PLAYED;
        const bool already_first = late && ray_note[v] == FirstNote(v);
        if (trigger || !already_first) position[v] = FirstNote(v);
        play = trigger || (late && !already_first);
      }
      if (play) Play(v);
      if (trigger) since_trigger[v] = 0;
    }
  }

  void View() {
    DrawFigure();
    if (text_ticks > 0) DrawText();
  }

  void DrawFigure() {
    for (int row = 0; row < 8; ++row) gfxBitmap(32, row * 8, 64, kImage[shape][row]);
    for (int v = 0; v < VOICES; ++v) DrawRay(ray_note[v], ray_age[v]);
  }

  void TurnParameter(int direction) {
    parameter = (parameter + (direction > 0 ? 1 : 2)) % 3;
    text_ticks = TEXT_TIME;
  }
  void TurnValue(int direction) {
    const int step = direction > 0 ? 1 : -1;
    if (parameter == 0) chaos = constrain(chaos + step * 5, 0, 100);
    if (parameter == 1) blood = (blood + step + SCALES) % SCALES;
    if (parameter == 2) SetShape((shape + step + SHAPES) % SHAPES);
    text_ticks = TEXT_TIME;
  }
  void NewNotes() {
    for (int i = 0; i < NOTES; ++i) note[i] = OtherNote(note[i]);
  }

  Saved Save() const {
    Saved s;
    for (int i = 0; i < NOTES; ++i) s.note[i] = note[i];
    s.chaos = chaos;
    s.blood = blood;
    s.shape = shape;
    return s;
  }
  void Restore(const Saved &s) {
    for (int i = 0; i < NOTES; ++i) note[i] = min(int(s.note[i]), RANGE - 1);
    chaos = min(int(s.chaos), 100);
    blood = s.blood % SCALES;
    SetShape(s.shape % SHAPES);
  }

private:
  static constexpr int SEMITONE = 128;
  static constexpr int VOLT = 1536;
  static constexpr int JUST_PLAYED = 167;  // 10 ms
  // Durate in chiamate del Controller, 16667 al secondo
  static constexpr int RAY_GROW = 2167;  // 130 ms: la retta arriva ai bordi
  static constexpr int RAY_FADE = 3667;  // 220 ms: comincia a sparire dalla punta
  static constexpr int RAY_END = 7167;   // 430 ms: sparita
  static constexpr int TEXT_TIME = 16667 * 5 / 2; // 2,5 secondi

  // Una retta: punto di partenza (x128), direzione (x16384), pixel fino ai due bordi
  struct Line {
    int16_t x, y, dx, dy;
    uint8_t ahead, behind;
  };

  static int NoteCount(int s) { return s == 0 ? 5 : NOTES; }
  int FirstNote(int v) const { return shape == 0 ? v : v * 3; }

  void SetShape(int s) {
    shape = s;
    for (int v = 0; v < VOICES; ++v) {
      position[v] = FirstNote(v);
      ray_age[v] = RAY_END;
    }
  }

  void Play(int v) {
    const int i = position[v] % NoteCount(shape);
    int chance = chaos;
    Modulate(chance, 1, 0, 100);
    if (int(random(100)) < chance) note[i] = OtherNote(note[i]);
    Out(v, InTune(note[i]) * SEMITONE);
    position[v] = (i + 1) % NoteCount(shape);
    ray_note[v] = i;
    ray_age[v] = 0;
  }

  bool InScale(int n) const { return n >= 0 && n < RANGE && (kScale[blood] >> (n % 12) & 1); }
  // La nota della scala piu' vicina. Le note salvate non cambiano:
  // tornando alla scala di prima si ritrova la melodia di prima.
  int InTune(int n) const {
    for (int d = 0; d < 12; ++d) {
      if (InScale(n - d)) return n - d;
      if (InScale(n + d)) return n + d;
    }
    return 0;
  }
  // Una nota a caso della scala, diversa da quella che suona adesso.
  // Senza scorrere tutte le note: quattro voci insieme devono stare in 60 us.
  int OtherNote(int old) const {
    const int mask = kScale[blood];
    int size = 0;
    for (int m = mask; m; m &= m - 1) ++size;
    const int now = InTune(old);
    int rank = now / 12 * size; // che posto ha nella scala
    for (int m = mask & ((1 << (now % 12)) - 1); m; m &= m - 1) ++rank;
    int pick = random(size * (RANGE / 12) - 1);
    if (pick >= rank) ++pick;
    int degree = pick % size;
    int n = 0;
    while (!(mask >> n & 1) || degree-- > 0) ++n;
    return pick / size * 12 + n;
  }

  void DrawRay(int i, int age) const {
    if (age >= RAY_END || i >= NoteCount(shape)) return;
    const Line &l = kLine[shape][i];
    DrawHalf(l, 1, l.ahead, age);
    DrawHalf(l, -1, l.behind, age);
  }
  static void DrawHalf(const Line &l, int direction, int length, int age) {
    const int grown = age < RAY_GROW ? age : RAY_GROW;
    const int head = (grown * length + RAY_GROW - 1) / RAY_GROW;
    const int tail = age > RAY_FADE ? (age - RAY_FADE) * length / (RAY_END - RAY_FADE) : 0;
    for (int i = tail; i < head; ++i) {
      const int x = (l.x * 128 + direction * l.dx * i + 8192) >> 14;
      const int y = (l.y * 128 + direction * l.dy * i + 8192) >> 14;
      if (x >= 0 && x < 128 && y >= 0 && y < 64) gfxPixel(x, y);
    }
  }

  void DrawText() const {
    char percent[5];
    int n = 0;
    if (chaos >= 100) percent[n++] = '1';
    if (chaos >= 10) percent[n++] = '0' + chaos / 10 % 10;
    percent[n++] = '0' + chaos % 10;
    percent[n++] = '%';
    percent[n] = 0;
    Print("CHAOS", 1, 1);
    Print(percent, 1, 8, false, parameter == 0);
    Print("BLOOD", 0, 1, true);
    Print(kScaleName[blood], 0, 8, true, parameter == 1);
    Print("FORMA", 1, 51);
    Print(kShapeName[shape], 1, 58, false, parameter == 2);
  }
  // Caratteri 3x5, piu' piccoli di quelli del modulo
  static void Print(const char *s, int x, int y, bool right = false, bool inverted = false) {
    const int width = strlen(s) * 4 - 1;
    if (right) x = 127 - width;
    graphics.clearRect(x - 1, y - 1, width + 2, 7);
    for (int c = 0; s[c]; ++c) {
      const char *at = strchr(kLetters, s[c]);
      if (!at) continue;
      const int bits = kGlyph[at - kLetters];
      for (int p = 0; p < 15; ++p)
        if (bits >> (14 - p) & 1) gfxPixel(x + c * 4 + p % 3, y + p / 3);
    }
    if (inverted) gfxInvert(x - 1, y - 1, width + 2, 7);
  }

  static constexpr const char *kLetters = "ABCDEFGHILMNOPRSTU0123456789%";
  static constexpr uint16_t kGlyph[] = {
      0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x5BED, 0x7497, 0x4927,
      0x5FED, 0x6B6D, 0x2B6A, 0x6BA4, 0x6BAD, 0x388E, 0x7492, 0x5B6F, 0x7B6F, 0x2C97,
      0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39AA, 0x7252, 0x7BEF, 0x7BCE, 0x52A5};
  static constexpr const char *kShapeName[SHAPES] = {"PENTACOLO", "DODICI", "DIAMANTE", "DODECAEDRO"};
  static constexpr const char *kScaleName[SCALES] = {"FRIGIO",    "LOCRIO",  "ARMONICA",  "DOMINANTE",
                                                     "UNGHERESE", "NAPOLET", "DIMINUITA", "CROMATICA"};
  // Bit 0 = C
  static constexpr uint16_t kScale[SCALES] = {0x5AB, 0x56B, 0x9AD, 0x5B3, 0x9CD, 0x9AB, 0xB6D, 0xFFF};

  // Ricavate dal prototipo: le figure (colonne da 32 a 95, bit 0 in alto) e le rette
  static constexpr uint8_t kImage[SHAPES][8][64] = {
      { // PENTACOLO
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 29, 225, 2, 4, 4, 24, 16, 32, 64, 128, 128, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 128, 128, 64, 32, 16, 24, 4, 4, 2, 225, 29, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 56, 192, 0, 0, 0, 0, 0, 0, 1, 2, 130, 68, 72, 40,
        16, 40, 72, 68, 130, 2, 1, 0, 0, 0, 0, 0, 0, 192, 56, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128, 64, 65, 46, 112, 144, 8, 4, 2, 1, 1, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 1, 1, 2, 4, 8, 144, 112, 46, 65, 64, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 128, 128, 64, 32, 32, 16, 8, 8, 4, 2, 2, 1, 0, 0, 0, 0, 0, 3, 28, 224, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 224, 28, 3, 0, 0, 0, 0, 0, 1, 2, 2, 4, 8, 8, 16, 32, 32, 64, 128, 128, 0, 0, 0, 0},
       {0, 0, 0, 6, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 14, 52, 196, 4, 4, 4, 4,
        4, 4, 4, 4, 4, 196, 52, 14, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 6, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 14, 240, 0, 0,
        0, 0, 0, 240, 14, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 56,
        192, 56, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
      },
      { // DODICI
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 224, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128, 120,
        6, 120, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128, 224, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 30, 225, 2, 4, 8, 16, 32, 64, 128, 0, 128, 120, 7, 0,
        0, 0, 7, 120, 128, 0, 128, 64, 32, 16, 8, 4, 2, 225, 30, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 2, 2, 6, 10, 20, 36, 68, 132, 8, 8, 8, 8, 16, 16, 17, 46, 240, 32, 32, 64, 64, 192, 125, 131, 132, 136, 208,
        32, 208, 136, 132, 131, 125, 192, 64, 64, 32, 32, 240, 46, 17, 16, 16, 8, 8, 8, 8, 132, 68, 36, 20, 10, 6, 2, 1, 0, 0, 0, 0},
       {0, 0, 0, 128, 128, 128, 128, 64, 64, 64, 64, 32, 32, 33, 34, 20, 24, 16, 40, 72, 136, 8, 143, 244, 228, 60, 11, 6, 2, 3, 1, 1,
        1, 1, 1, 3, 2, 6, 11, 60, 228, 244, 143, 8, 136, 72, 40, 16, 24, 20, 34, 33, 32, 32, 64, 64, 64, 64, 128, 128, 128, 128, 0, 0},
       {0, 1, 1, 2, 2, 2, 2, 4, 4, 4, 4, 8, 8, 8, 136, 80, 48, 16, 40, 36, 34, 33, 226, 94, 79, 120, 160, 192, 128, 128, 0, 0,
        0, 0, 0, 128, 128, 192, 160, 120, 79, 94, 226, 33, 34, 36, 40, 16, 48, 80, 136, 8, 8, 8, 4, 4, 4, 4, 2, 2, 2, 2, 1, 1},
       {0, 0, 0, 0, 0, 0, 128, 192, 160, 80, 72, 68, 66, 33, 32, 32, 32, 16, 16, 16, 232, 30, 9, 8, 4, 4, 7, 124, 130, 67, 35, 23,
        9, 23, 35, 67, 130, 124, 7, 4, 4, 8, 9, 30, 232, 16, 16, 16, 32, 32, 32, 33, 66, 68, 72, 80, 160, 192, 128, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 240, 15, 128, 64, 32, 16, 8, 4, 2, 1, 3, 60, 192, 0,
        0, 0, 192, 60, 3, 1, 2, 4, 8, 16, 32, 64, 128, 15, 240, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 60,
        192, 60, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 7, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
      },
      { // DIAMANTE
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 31, 229, 26, 36, 196, 24, 16, 32, 64, 128, 128, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 128, 128, 64, 32, 16, 24, 196, 36, 26, 229, 31, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 56, 192, 1, 6, 4, 8, 48, 64, 129, 2, 2, 4, 8, 8,
        240, 8, 8, 4, 2, 2, 129, 64, 48, 8, 4, 6, 1, 192, 56, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128, 64, 65, 46, 16, 32, 32, 96, 64, 65, 66, 140, 144, 160, 192,
        255, 192, 160, 144, 140, 66, 65, 64, 96, 32, 32, 16, 46, 65, 64, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 128, 128, 64, 32, 160, 144, 136, 72, 68, 66, 34, 33, 32, 16, 16, 16, 16, 8, 8, 8, 4, 4, 132, 66, 50, 10, 7,
        255, 7, 10, 50, 66, 132, 4, 4, 8, 8, 8, 16, 16, 16, 16, 32, 33, 34, 66, 68, 72, 136, 144, 160, 32, 64, 128, 128, 0, 0, 0, 0},
       {0, 0, 0, 6, 7, 6, 5, 5, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 12, 51, 192, 0, 0, 0, 0,
        255, 0, 0, 0, 0, 192, 51, 12, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 6, 7, 6, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 14, 240, 0, 0,
        255, 0, 0, 240, 14, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 56,
        255, 56, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
      },
      { // DODECAEDRO
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 252, 116, 140, 24, 56, 72, 80, 144, 16, 32, 32, 32, 64, 64, 64, 128,
        128, 128, 64, 64, 64, 32, 32, 32, 16, 144, 80, 72, 56, 24, 140, 116, 252, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 3, 60, 192, 0, 0, 0, 1, 2, 2, 4, 8, 136, 144, 96,
        255, 96, 144, 136, 8, 4, 2, 2, 1, 0, 0, 0, 192, 60, 3, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128, 96, 16, 15, 8, 16, 144, 81, 62, 112, 176, 40, 72, 68, 194, 129, 128, 128, 0,
        255, 0, 128, 128, 129, 194, 68, 72, 40, 176, 112, 62, 81, 144, 16, 8, 15, 16, 96, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 128, 192, 112, 40, 22, 17, 8, 4, 4, 2, 1, 1, 0, 0, 0, 0, 3, 60, 192, 0, 128, 64, 48, 8, 7,
        1, 7, 8, 48, 64, 128, 0, 192, 60, 3, 0, 0, 0, 0, 1, 1, 2, 4, 4, 8, 17, 22, 40, 112, 192, 128, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 3, 3, 2, 6, 6, 6, 10, 10, 10, 18, 18, 18, 34, 34, 34, 66, 66, 178, 14, 3, 7, 58, 194, 2, 2, 2,
        2, 2, 2, 2, 194, 58, 7, 3, 14, 178, 66, 66, 34, 34, 34, 18, 18, 18, 10, 10, 10, 6, 6, 6, 2, 3, 3, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 4, 24, 32, 193, 14, 240, 0,
        0, 0, 240, 14, 193, 32, 24, 4, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 15,
        24, 15, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
      },
  };
  static constexpr Line kLine[SHAPES][NOTES] = {
      {{8192, 8064, -5323, -16384, 64, 1}, {5860, 886, 16384, 11904, 78, 10}, {11966, 5322, -16384, 0, 94, 34},
       {4418, 5322, 16384, -11904, 58, 30}, {10524, 886, -5323, 16384, 57, 7}},
      {{8192, 8064, -4390, -16384, 64, 1}, {6208, 660, 16384, 16384, 58, 6}, {11628, 6080, -16384, -4390, 91, 37},
       {4224, 4096, 16384, -4390, 95, 34}, {11628, 2111, -16384, 16384, 47, 17}, {6208, 7532, 4390, -16384, 59, 5},
       {8192, 128, 4390, 16384, 63, 2}, {10176, 7532, -16384, -16384, 59, 5}, {4756, 2112, 16384, 4390, 90, 38},
       {12160, 4096, -16384, 4390, 96, 33}, {4756, 6080, 16384, -16384, 48, 16}, {10175, 660, -4390, 16384, 58, 6}},
      {{8192, 4096, 0, 16384, 32, 33}, {8192, 8064, -5324, -16384, 64, 1}, {7301, 5322, -16384, -1, 58, 70},
       {4418, 5323, 16384, -11905, 58, 30}, {6750, 3628, -5323, -16384, 29, 35}, {5859, 886, 11904, 16384, 57, 7},
       {8192, 4096, 0, -16384, 33, 32}, {8192, 2580, 16384, -11903, 28, 59}, {10525, 886, -5323, 16384, 57, 7},
       {9634, 3627, 16384, 11905, 48, 40}, {11966, 5322, -16384, 1, 94, 34}, {9082, 5322, -11904, -16384, 42, 22}},
      {{8192, 4096, -11904, 16384, 32, 33}, {6106, 6967, 16384, -5323, 80, 27}, {11567, 5192, -16384, -11904, 56, 31},
       {6106, 1225, 5323, 16384, 54, 10}, {8192, 7645, 11904, -16384, 60, 4}, {11567, 2999, -16384, 0, 91, 37},
       {4817, 2999, 16384, -5323, 73, 38}, {10278, 1225, -11904, 16384, 54, 10}, {8192, 4096, -16384, 5323, 65, 64},
       {4817, 5193, 16384, 5323, 70, 38}, {10278, 6967, -5323, -16384, 55, 9}, {8192, 547, 0, 16384, 59, 5}},
  };

  // In semitoni da C1. Partenza come nel prototipo.
  uint8_t note[NOTES] = {12, 31, 24, 3, 36, 20, 43, 7, 27, 15, 40, 22};
  int chaos = 0;
  int blood = 0;
  int shape = 0;

  int position[VOICES] = {0, 1, 2, 3};
  volatile int ray_note[VOICES] = {0, 0, 0, 0};
  volatile int ray_age[VOICES] = {RAY_END, RAY_END, RAY_END, RAY_END};
  int since_trigger[VOICES] = {JUST_PLAYED, JUST_PLAYED, JUST_PLAYED, JUST_PLAYED};
  bool gate = false;
  int parameter = 0;
  volatile int text_ticks = 0;
};

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr const char *Pentacolo::kLetters;
constexpr uint16_t Pentacolo::kGlyph[];
constexpr const char *Pentacolo::kShapeName[];
constexpr const char *Pentacolo::kScaleName[];
constexpr uint16_t Pentacolo::kScale[];
constexpr uint8_t Pentacolo::kImage[Pentacolo::SHAPES][8][64];
constexpr Pentacolo::Line Pentacolo::kLine[Pentacolo::SHAPES][Pentacolo::NOTES];

Pentacolo pentacolo_instance;

void PENTACOLO_init() { pentacolo_instance.BaseStart(); }
static constexpr size_t PENTACOLO_storageSize() { return sizeof(Pentacolo::Saved); }
static size_t PENTACOLO_save(void *storage) {
  const Pentacolo::Saved s = pentacolo_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t PENTACOLO_restore(const void *storage) {
  Pentacolo::Saved s;
  memcpy(&s, storage, sizeof(s));
  pentacolo_instance.Restore(s);
  return sizeof(s);
}
void PENTACOLO_isr() { pentacolo_instance.BaseController(); }
void PENTACOLO_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) pentacolo_instance.Resume();
}
void PENTACOLO_loop() {}
void PENTACOLO_menu() { pentacolo_instance.BaseView(); }
void PENTACOLO_screensaver() { pentacolo_instance.DrawFigure(); }

void PENTACOLO_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_R) pentacolo_instance.NewNotes();
}
void PENTACOLO_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) pentacolo_instance.TurnParameter(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) pentacolo_instance.TurnValue(event.value);
}

#endif // ENABLE_APP_PENTACOLO
