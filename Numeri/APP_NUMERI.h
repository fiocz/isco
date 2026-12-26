// Numeri: quattro sequencer di trigger, app a tutto schermo per O_C Phazerville (T32)
//
//   Ogni numero e' il passo che corre; si inverte quando su quel passo c'e' un trigger.
//   A, B, C, D = trigger dei quattro sequencer, ognuno lungo da 1 a 16 passi
//   TR1 = clock per tutti. B, C e D possono usare il proprio: TR2, TR3, TR4
//   CV1 = un gate sopra 2 V riporta tutti al passo 1
//   Encoder sinistro = quale sequencer  (premi: la sequenza finisce qui)
//   Encoder destro   = quale passo      (premi: metti / togli il trigger)
//   Pulsante su      = clock del sequencer scelto: TR1 <-> il suo ingresso
//
// Per attivarla: -DENABLE_APP_NUMERI in platformio.ini e in OC_apps.cpp
//   #include "APP_NUMERI.h"
//   DECLARE_APP('4','T', "Numeri", NUMERI),

#ifdef ENABLE_APP_NUMERI

#include "HSApplication.h"

class Numeri : public HSApplication {
public:
  static constexpr int TRACKS = 4;
  static constexpr int STEPS = 16;

  struct Saved {
    uint16_t pattern[TRACKS];
    uint8_t length[TRACKS];
    uint8_t own_clock; // un bit per sequencer
  };

  void Start() {
    for (int t = 0; t < TRACKS; ++t) {
      playing[t] = -1;
      since_clock[t] = JUST_CLOCKED;
    }
  }
  void Resume() {}

  void Controller() {
    if (edit_ticks > 0) --edit_ticks;

    // Gate di reset su CV1, con isteresi
    const int cv = In(0);
    const bool reset = !gate && cv > 2 * VOLT;
    if (reset) gate = true;
    else if (cv < VOLT) gate = false;

    for (int t = 0; t < TRACKS; ++t) {
      const bool tick = Clock(OwnClock(t) ? t : 0);
      if (since_clock[t] < JUST_CLOCKED) ++since_clock[t];

      if (reset) {
        // Reset appena dopo il clock: vale per il passo appena partito.
        // Altrimenti il passo 1 parte con il prossimo clock.
        if (!tick && since_clock[t] < JUST_CLOCKED) {
          if (playing[t] != 0) Play(t, 0);
        } else {
          restart[t] = true;
        }
      }
      if (tick) {
        Play(t, (restart[t] || playing[t] + 1 >= length[t]) ? 0 : playing[t] + 1);
        restart[t] = false;
        since_clock[t] = 0;
      }
    }
  }

  void View() {
    DrawNumbers(true);
    gfxRect(selected * 32 + 1, 55, 30, 3);
  }

  void DrawNumbers(bool with_edit) {
    for (int t = 0; t < TRACKS; ++t) {
      const int x = t * 32;
      const bool edit = with_edit && t == selected && edit_ticks > 0;
      const int now = playing[t];
      const int step = edit ? cursor : max(now, 0);

      if (edit) DrawFrame(x, cursor >= length[t]);
      if (OwnClock(t)) gfxRect(x + 13, 0, 6, 3);

      const int n = step + 1;
      if (n < 10) {
        DrawDigit(n, x + 11);
      } else {
        DrawDigit(1, x + 5);
        DrawDigit(n - 10, x + 17);
      }
      if ((edit || now >= 0) && HasTrigger(t, step)) gfxInvert(x + 2, 8, 28, 40);
    }
  }

  void TurnTrack(int direction) {
    selected = (selected + (direction > 0 ? 1 : TRACKS - 1)) % TRACKS;
    cursor = min(cursor, length[selected] - 1);
    edit_ticks = 0;
  }
  void TurnStep(int direction) {
    cursor = (cursor + (direction > 0 ? 1 : STEPS - 1)) % STEPS;
    edit_ticks = EDIT_TIME;
  }
  // Senza cornice la prima pressione la fa solo apparire
  void ToggleTrigger() {
    if (edit_ticks > 0) pattern[selected] ^= 1 << cursor;
    edit_ticks = EDIT_TIME;
  }
  void EndHere() {
    if (edit_ticks > 0) length[selected] = cursor + 1;
    edit_ticks = EDIT_TIME;
  }
  void ToggleClock() {
    if (selected > 0) own_clock ^= 1 << selected; // A e' sempre su TR1
  }

  Saved Save() const {
    Saved s;
    memset(&s, 0, sizeof(s));
    for (int t = 0; t < TRACKS; ++t) {
      s.pattern[t] = pattern[t];
      s.length[t] = length[t];
    }
    s.own_clock = own_clock;
    return s;
  }
  void Restore(const Saved &s) {
    for (int t = 0; t < TRACKS; ++t) {
      pattern[t] = s.pattern[t];
      length[t] = constrain(int(s.length[t]), 1, STEPS);
    }
    own_clock = s.own_clock & 0b1110;
  }

private:
  static constexpr int VOLT = 1536;
  static constexpr int JUST_CLOCKED = 167;    // 10 ms
  static constexpr int EDIT_TIME = 16667 * 5 / 2; // 2,5 secondi

  bool OwnClock(int t) const { return (own_clock >> t) & 1; }
  bool HasTrigger(int t, int step) const { return (pattern[t] >> step) & 1; }
  void Play(int t, int step) {
    playing[t] = step;
    if (HasTrigger(t, step)) ClockOut(t);
  }

  // Cifre 5x7, disegnate larghe 10 e alte 28 pixel
  static void DrawDigit(int digit, int x) {
    static constexpr uint8_t kDigits[10][7] = {
        {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
        {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},
        {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
        {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
        {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}};
    for (int r = 0; r < 7; ++r)
      for (int k = 0; k < 5; ++k)
        if (kDigits[digit][r] >> (4 - k) & 1) gfxRect(x + k * 2, 14 + r * 4, 2, 4);
  }

  // Cornice del passo che si sta scegliendo; tratteggiata oltre la fine
  static void DrawFrame(int x, bool dashed) {
    for (int k = 0; k < 32; ++k) {
      if (dashed && k % 4 > 1) continue;
      gfxPixel(x + k, 5);
      gfxPixel(x + k, 50);
    }
    for (int k = 0; k < 46; ++k) {
      if (dashed && k % 4 > 1) continue;
      gfxPixel(x, 5 + k);
      gfxPixel(x + 31, 5 + k);
    }
  }

  // Bit 0 = passo 1. Partenza come nel prototipo.
  uint16_t pattern[TRACKS] = {0x1111, 0x0410, 0x0015, 0x0009};
  int length[TRACKS] = {16, 12, 7, 5};
  uint8_t own_clock = 0;

  int playing[TRACKS] = {-1, -1, -1, -1}; // -1 = nessun clock ancora
  int since_clock[TRACKS] = {JUST_CLOCKED, JUST_CLOCKED, JUST_CLOCKED, JUST_CLOCKED};
  bool restart[TRACKS] = {false, false, false, false};
  bool gate = false;
  int selected = 0;
  int cursor = 0;
  volatile int edit_ticks = 0;
};

Numeri numeri_instance;

void NUMERI_init() { numeri_instance.BaseStart(); }
static constexpr size_t NUMERI_storageSize() { return sizeof(Numeri::Saved); }
static size_t NUMERI_save(void *storage) {
  const Numeri::Saved s = numeri_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t NUMERI_restore(const void *storage) {
  Numeri::Saved s;
  memcpy(&s, storage, sizeof(s));
  numeri_instance.Restore(s);
  return sizeof(s);
}
void NUMERI_isr() { numeri_instance.BaseController(); }
void NUMERI_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) numeri_instance.Resume();
}
void NUMERI_loop() {}
void NUMERI_menu() { numeri_instance.BaseView(); }
void NUMERI_screensaver() { numeri_instance.DrawNumbers(false); }

void NUMERI_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_L) numeri_instance.EndHere();
  if (event.control == OC::CONTROL_BUTTON_R) numeri_instance.ToggleTrigger();
  if (event.control == OC::CONTROL_BUTTON_UP) numeri_instance.ToggleClock();
}
void NUMERI_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) numeri_instance.TurnTrack(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) numeri_instance.TurnStep(event.value);
}

#endif // ENABLE_APP_NUMERI
