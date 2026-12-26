// Quadriade: sequencer di accordi a 8 passi, app a tutto schermo per O_C Phazerville (T32)
//
//   A = nota scelta, B = terza, C = quinta, D = settima (1 V/oct, C1 = 0 V)
//   TR1 = passo successivo       TR2 = riparte dal primo passo
//   Encoder sinistro = passo     (premi: la sequenza finisce qui)
//   Encoder destro   = valore    (premi: nota <-> accordo)
//   Prima del primo clock le uscite danno il passo scelto, per accordare e ascoltare.
//
// Per attivarla: -DENABLE_APP_QUADRIADE in platformio.ini e in OC_apps.cpp
//   #include "APP_QUADRIADE.h"
//   DECLARE_APP('A','K', "Quadriade", QUADRIADE),

#ifdef ENABLE_APP_QUADRIADE

#include "HSApplication.h"

class Quadriade : public HSApplication {
public:
  static constexpr int STEPS = 8;

  struct Saved {
    uint8_t note[STEPS];
    uint8_t chord[STEPS];
    uint8_t length;
  };

  void Start() {
    playing = -1;
    since_clock = JUST_CLOCKED;
  }
  void Resume() {}

  void Controller() {
    const bool tick = Clock(0);
    if (since_clock < JUST_CLOCKED) ++since_clock;

    if (Clock(1)) {
      // Se il reset arriva appena dopo il clock, vale per il passo gia' partito.
      // Altrimenti il primo passo parte con il prossimo clock.
      if (!tick && since_clock < JUST_CLOCKED) playing = 0;
      else restart = true;
    }
    if (tick) {
      playing = (restart || playing + 1 >= length) ? 0 : playing + 1;
      restart = false;
      since_clock = 0;
    }

    const int s = playing < 0 ? selected : playing;
    for (int v = 0; v < 4; ++v) Out(v, Note(s, v) * SEMITONE);
  }

  void View() {
    DrawSteps();
    gfxRect(selected * 16, 47, 15, 2);

    gfxPrint(1, 54, selected + 1);
    const int n = note[selected];
    gfxPrint(20, 54, kNames[n % 12]);
    gfxPrint(n / 12 + 1);
    gfxPrint(56, 54, kChords[chord[selected]].name);

    if (edit_chord) gfxInvert(55, 53, Width(kChords[chord[selected]].name) + 2, 10);
    else gfxInvert(19, 53, Width(kNames[n % 12]) + 8, 10);
  }

  void DrawSteps() {
    int low = 127, high = 0;
    for (int s = 0; s < STEPS; ++s) {
      low = min(low, Note(s, 0));
      high = max(high, Note(s, 3));
    }
    const int span = max(24, high - low);
    const int now = playing;

    for (int s = 0; s < STEPS; ++s) {
      const int x = s * 16;
      if (s < length) {
        for (int v = 0; v < 4; ++v) {
          const int d = Note(s, v) - low;
          gfxRect(x + 2, 42 - (80 * d + span - 1) / (2 * span), 11, 2);
        }
      } else {
        gfxRect(x + 7, 22, 1, 1);
      }
      if (s == now) gfxInvert(x, 0, 15, 46);
    }
  }

  void TurnStep(int direction) {
    selected = (selected + (direction > 0 ? 1 : STEPS - 1)) % STEPS;
  }
  void TurnValue(int direction) {
    if (edit_chord)
      chord[selected] = (chord[selected] + (direction > 0 ? 1 : CHORDS - 1)) % CHORDS;
    else
      note[selected] = constrain(note[selected] + direction, 0, NOTE_MAX);
  }
  void EndHere() { length = selected + 1; }
  void ToggleValue() { edit_chord = !edit_chord; }

  Saved Save() const {
    Saved s;
    for (int i = 0; i < STEPS; ++i) {
      s.note[i] = note[i];
      s.chord[i] = chord[i];
    }
    s.length = length;
    return s;
  }
  void Restore(const Saved &s) {
    for (int i = 0; i < STEPS; ++i) {
      note[i] = constrain(int(s.note[i]), 0, NOTE_MAX);
      chord[i] = constrain(int(s.chord[i]), 0, CHORDS - 1);
    }
    length = constrain(int(s.length), 1, STEPS);
  }

private:
  static constexpr int SEMITONE = 128;
  static constexpr int NOTE_MAX = 47;           // da C1 a B4
  static constexpr uint32_t JUST_CLOCKED = 167; // 10 ms

  struct Chord {
    const char *name;
    uint8_t interval[4]; // semitoni: fondamentale, terza, quinta, settima
  };
  static constexpr int CHORDS = 8;
  static constexpr Chord kChords[CHORDS] = {
      {"Magg7", {0, 4, 7, 11}},   {"Min7", {0, 3, 7, 10}},
      {"Dom7", {0, 4, 7, 10}},    {"MinMa7", {0, 3, 7, 11}},
      {"Semidim", {0, 3, 6, 10}}, {"Dim7", {0, 3, 6, 9}},
      {"Aum7", {0, 4, 8, 11}},    {"Sus4", {0, 5, 7, 10}}};
  static constexpr const char *kNames[12] = {"C",  "C#", "D",  "D#", "E",  "F",
                                             "F#", "G",  "G#", "A",  "A#", "B"};

  int Note(int step, int voice) const {
    return note[step] + kChords[chord[step]].interval[voice];
  }
  static int Width(const char *s) { return int(strlen(s)) * 6; }

  uint8_t note[STEPS] = {24, 20, 17, 19, 24, 27, 26, 19};
  uint8_t chord[STEPS] = {1, 0, 1, 2, 1, 0, 4, 2};
  int length = STEPS;
  int selected = 0;
  int playing = -1; // -1 = nessun clock ancora
  uint32_t since_clock = JUST_CLOCKED;
  bool restart = false;
  bool edit_chord = false;
};

Quadriade quadriade_instance;

void QUADRIADE_init() { quadriade_instance.BaseStart(); }
static constexpr size_t QUADRIADE_storageSize() { return sizeof(Quadriade::Saved); }
static size_t QUADRIADE_save(void *storage) {
  const Quadriade::Saved s = quadriade_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t QUADRIADE_restore(const void *storage) {
  Quadriade::Saved s;
  memcpy(&s, storage, sizeof(s));
  quadriade_instance.Restore(s);
  return sizeof(s);
}
void QUADRIADE_isr() { quadriade_instance.BaseController(); }
void QUADRIADE_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) quadriade_instance.Resume();
}
void QUADRIADE_loop() {}
void QUADRIADE_menu() { quadriade_instance.BaseView(); }
void QUADRIADE_screensaver() { quadriade_instance.DrawSteps(); }

void QUADRIADE_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_L) quadriade_instance.EndHere();
  if (event.control == OC::CONTROL_BUTTON_R) quadriade_instance.ToggleValue();
}
void QUADRIADE_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) quadriade_instance.TurnStep(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) quadriade_instance.TurnValue(event.value);
}

#endif // ENABLE_APP_QUADRIADE
