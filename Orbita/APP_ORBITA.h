// Orbita: LFO circolare con wavefolder, app a tutto schermo per O_C Phazerville (T32)
//
//   Encoder sinistro = velocita' (premi: pallina all'inizio)   Encoder destro = folder
//   TR1 = riparte da capo        TR2 = clock (un giro per clock, x o /)
//   CV1 = velocita' (V/oct)      CV2 = folder
//   A = orizzontale, B = verticale (+-3 V)
//   C, D = le stesse due onde senza folder (+-3 V)
//
// Per attivarla: -DENABLE_APP_ORBITA in platformio.ini e in OC_apps.cpp
//   #include "APP_ORBITA.h"
//   DECLARE_APP('O','R', "Orbita", ORBITA),

#ifdef ENABLE_APP_ORBITA

#include "HSApplication.h"
#include "tideslite.h"
#include "util/util_phase_extractor.h"

class Orbita : public HSApplication {
public:
  struct Saved {
    int16_t pitch;
    int8_t fold;
    int8_t ratio;
  };

  void Start() {
    phase = 0;
    extractor.Init();
  }
  void Resume() {}

  void Controller() {
    if (knob_accel > (1 << 8)) knob_accel--;

    if (Clock(0)) reset_pending = true;
    const bool tick = Clock(1);

    // Due clock vicini agganciano il giro; senza clock per 8 s torna libero.
    if (tick) {
      if (!clocked && since_clock < CLOCK_TIMEOUT) {
        clocked = true;
        reset_pending = true;
      }
      since_clock = 0;
    } else if (since_clock < CLOCK_TIMEOUT) {
      ++since_clock;
    } else {
      clocked = false;
    }

    const bool reset = reset_pending;
    reset_pending = false;
    const uint32_t clocked_phase = extractor.Advance(tick, clocked && reset, ratio);
    if (clocked) {
      phase = clocked_phase;
    } else {
      if (reset) phase = 0;
      const int p = constrain(pitch + In(0), PITCH_MIN, PITCH_CV_MAX);
      phase += ComputePhaseIncrement(p);
    }
    int f = fold * FOLD_ONE / 100;
    Modulate(f, 1, 0, FOLD_ONE);
    fold_mod = f;

    const int x = Sine(phase + QUARTER), y = Sine(phase);
    Out(0, ToCV(Fold(x, f)));
    Out(1, ToCV(Fold(y, f)));
    Out(2, ToCV(x));
    Out(3, ToCV(y));
  }

  void View() {
    DrawOrbit();
    DrawSpeed();
    gfxPrint(98, 46, fold);
    gfxPrint("%");
    gfxPrint(98, 56, "Fold");
  }

  void DrawOrbit() {
    const int f = fold_mod;
    const uint32_t ball = phase;

    int x0 = PixelX(0, f), y0 = PixelY(0, f);
    for (int i = 1; i <= SEGMENTS; ++i) {
      const uint32_t p = uint32_t(i) * (0xffffffffu / SEGMENTS + 1);
      const int x1 = PixelX(p, f), y1 = PixelY(p, f);
      gfxLine(x0, y0, x1, y1);
      x0 = x1;
      y0 = y1;
    }

    // Pallina, con un bordo nero che la stacca dalla linea
    const int bx = PixelX(ball, f), by = PixelY(ball, f);
    graphics.clearRect(bx - 4, by - 4, 9, 9);
    gfxRect(bx - 1, by - 3, 3, 7);
    gfxRect(bx - 2, by - 2, 5, 5);
    gfxRect(bx - 3, by - 1, 7, 3);
  }

  void ResetBall() { reset_pending = true; }

  void TurnSpeed(int direction) {
    if (clocked) {
      ratio = constrain(ratio + direction, -31, 31);
    } else {
      pitch = constrain(pitch + (knob_accel >> 4) * direction, PITCH_MIN, PITCH_MAX);
      if (knob_accel < (1 << 12)) knob_accel <<= 1;
    }
  }

  void TurnFold(int direction) { fold = constrain(fold + direction, 0, 100); }

  Saved Save() const { return Saved{int16_t(pitch), int8_t(fold), int8_t(ratio)}; }
  void Restore(const Saved &s) {
    pitch = constrain(int(s.pitch), PITCH_MIN, PITCH_MAX);
    fold = constrain(int(s.fold), 0, 100);
    ratio = constrain(int(s.ratio), -31, 31);
  }

private:
  static constexpr uint32_t QUARTER = 0x40000000u;
  static constexpr uint32_t CLOCK_TIMEOUT = 16667u * 8;
  static constexpr int FOLD_ONE = 1024;          // folder al 100%
  static constexpr int PITCH_MIN = -10 * 1536;   // circa un giro ogni 2 minuti
  static constexpr int PITCH_MAX = 3 * 1536;     // circa 65 Hz
  static constexpr int PITCH_CV_MAX = 6 * 1536;
  static constexpr int SEGMENTS = 240;
  static constexpr int CX = 64, CY = 32, RADIUS = 27; // la pallina non esce mai

  // Un quarto di seno, da 0 a 90 gradi
  static constexpr int16_t kQuarterSine[66] = {
    0, 804, 1608, 2410, 3212, 4011, 4808, 5602, 6393, 7179, 7962,
    8739, 9512, 10278, 11039, 11793, 12539, 13279, 14010, 14732, 15446, 16151,
    16846, 17530, 18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594, 23170,
    23731, 24279, 24811, 25329, 25832, 26319, 26790, 27245, 27683, 28105, 28510,
    28898, 29268, 29621, 29956, 30273, 30571, 30852, 31113, 31356, 31580, 31785,
    31971, 32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757, 32767, 32767,
  };

  static int Sine(uint32_t p) {
    const uint32_t half = p & 0x7fffffffu;
    const uint32_t q = half <= QUARTER ? half : 0x80000000u - half; // 0..2^30
    const uint32_t i = q >> 24;
    const int frac = (q >> 8) & 0xffff;
    const int a = kQuarterSine[i];
    const int v = a + (((kQuarterSine[i + 1] - a) * frac) >> 16);
    return (p & 0x80000000u) ? -v : v;
  }

  static int Gain(int x, int f) { return x * (FOLD_ONE + 4 * f) / FOLD_ONE; }

  // Folder classico: amplifica da 1x a 5x e rimbalza ai limiti, pieghe nette
  static int Fold(int x, int f) {
    const int w = (Gain(x, f) + 32767) & 0x1ffff;
    return w < 65536 ? w - 32767 : 131071 - w - 32767;
  }
  static int ToCV(int v) {
    const int cv = v * HSAPPLICATION_3V / 32767;
    return OC::DAC::kOctaveZero == 0 ? cv + HSAPPLICATION_3V : cv;
  }

  static int Round(int v) { return (v * RADIUS + (v < 0 ? -16383 : 16383)) / 32767; }
  static int PixelX(uint32_t p, int f) { return CX + Round(Fold(Sine(p + QUARTER), f)); }
  static int PixelY(uint32_t p, int f) { return CY - Round(Fold(Sine(p), f)); }

  void DrawSpeed() {
    if (clocked) {
      gfxPrint(1, 46, ratio >= 0 ? "x" : "/");
      gfxPrint(ratio >= 0 ? ratio + 1 : 1 - ratio);
      gfxPrint(1, 56, "Clock");
      return;
    }
    // Giri al secondo, oppure secondi per giro quando e' molto lento
    const uint32_t mhz = (uint64_t(ComputePhaseIncrement(pitch)) * 16667000u) >> 32;
    const bool slow = mhz < 100;
    const uint32_t cents = slow ? 100000u / (mhz ? mhz : 1) : mhz / 10;
    gfxPrint(1, 46, int(cents / 100));
    if (cents < 10000) {
      gfxPrint(".");
      gfxPrint(int(cents / 10 % 10));
      if (cents < 1000) gfxPrint(int(cents % 10));
    }
    gfxPrint(1, 56, slow ? "sec" : "Hz");
  }

  PhaseExtractor<> extractor;
  uint32_t phase = 0;
  uint32_t since_clock = CLOCK_TIMEOUT;
  int pitch = -6976; // circa 0,35 Hz
  int fold = 0;      // 0..100
  int ratio = 0;     // 0 = x1, 1 = x2, -1 = /2
  int fold_mod = 0;
  int knob_accel = 1 << 8;
  bool clocked = false;
  volatile bool reset_pending = false;
};

Orbita orbita_instance;

void ORBITA_init() { orbita_instance.BaseStart(); }
static constexpr size_t ORBITA_storageSize() { return sizeof(Orbita::Saved); }
static size_t ORBITA_save(void *storage) {
  const Orbita::Saved s = orbita_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t ORBITA_restore(const void *storage) {
  Orbita::Saved s;
  memcpy(&s, storage, sizeof(s));
  orbita_instance.Restore(s);
  return sizeof(s);
}
void ORBITA_isr() { orbita_instance.BaseController(); }
void ORBITA_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) orbita_instance.Resume();
}
void ORBITA_loop() {}
void ORBITA_menu() { orbita_instance.BaseView(); }
void ORBITA_screensaver() { orbita_instance.DrawOrbit(); }

void ORBITA_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_L) orbita_instance.ResetBall();
}
void ORBITA_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) orbita_instance.TurnSpeed(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) orbita_instance.TurnFold(event.value);
}

#endif // ENABLE_APP_ORBITA
