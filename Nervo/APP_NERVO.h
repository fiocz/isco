// Nervo: una corda che vibra, app a tutto schermo per O_C Phazerville (T32)
//
//   Un trigger pizzica la corda, lei scatta, trema e si spegne.
//   A, B, C, D = quattro punti della stessa corda, da -3 a +3 V
//   TR1 = pizzica    TR2 = pizzica al contrario, dal lato opposto
//   TR3 = ferma la corda con la mano    TR4 = pizzica in un punto a caso
//   CV1 = si somma a Tensione    CV2 = si somma a Punto  (6 V = 100)
//   Encoder sinistro = quale parametro (Tensione, Freno, Punto)
//   Encoder destro   = il suo valore   (premi: pizzica a mano)
//   Le scritte si vedono solo quando giri un encoder.
//
// Per attivarla: -DENABLE_APP_NERVO in platformio.ini e in OC_apps.cpp
//   #include "APP_NERVO.h"
//   DECLARE_APP('N','V', "Nervo", NERVO),

#ifdef ENABLE_APP_NERVO

#include "HSApplication.h"

class Nervo : public HSApplication {
public:
  static constexpr int NODES = 128; // punti della corda, uno per colonna
  static constexpr int OUTS = 4;

  struct Saved {
    uint8_t tension, brake, point;
  };

  void Start() {}
  void Resume() {}

  void Controller() {
    if (text_ticks > 0) --text_ticks;

    // La mano annulla i colpi arrivati prima; uno nello stesso istante suona dopo
    if (Clock(2)) {
      waiting = 0;
      job = MUTE;
      job_step = 0;
    }
    if (Clock(0) || by_hand) {
      by_hand = false;
      waiting |= 1;
    }
    if (Clock(1)) waiting |= 2;
    if (Clock(3)) waiting |= 4;
    if (waiting && job == NONE) NextPluck();
    if (waiting && job == MUTE) {
      job = CLEAR; // la mano e' sulla corda: il colpo parte da ferma
      job_step = 0;
    }

    if (job == CLEAR) {
      Clear();
    } else if (job == ADD || job == SCALE) {
      WorkOnPluck(); // meno di un millesimo di secondo; le uscite aspettano
    } else {
      if (job == MUTE) Fade();
      Move();
    }
  }

  void View() {
    DrawString();
    if (text_ticks > 0) DrawText();
  }

  void DrawString() const {
    int last = -1;
    for (int x = 0; x < NODES; ++x) {
      const int y = constrain((32 * ONE - At(x) * 30) >> 14, 0, 63);
      const int from = last < 0 ? y : last < y ? last + 1 : last > y ? last - 1 : y;
      gfxRect(x, min(from, y), 1, abs(y - from) + 1);
      last = y;
    }
  }

  void TurnParameter(int direction) {
    parameter = (parameter + (direction > 0 ? 1 : 2)) % 3;
    text_ticks = TEXT_TIME;
  }
  void TurnValue(int direction) {
    value[parameter] = constrain(value[parameter] + (direction > 0 ? 5 : -5), 0, 100);
    text_ticks = TEXT_TIME;
  }
  void PluckByHand() { by_hand = true; }

  Saved Save() const {
    return Saved{uint8_t(value[0]), uint8_t(value[1]), uint8_t(value[2])};
  }
  void Restore(const Saved &s) {
    value[0] = min(int(s.tension), 100);
    value[1] = min(int(s.brake), 100);
    value[2] = min(int(s.point), 100);
  }

private:
  static constexpr int ONE = 1 << 14;       // corda tirata al massimo
  static constexpr int THREE_VOLTS = 4608;
  static constexpr int CHUNK = 16;          // punti lavorati per ogni chiamata
  static constexpr int TEXT_TIME = 16667 * 5 / 2; // 2,5 secondi
  enum Job { NONE, ADD, SCALE, MUTE, CLEAR };

  // La corda sono due onde che viaggiano in versi opposti e si rovesciano agli
  // estremi. Invece di spostare 128 numeri si sposta il punto da cui si leggono.
  int16_t &Right(int i) { return right[(i - offset) & (NODES - 1)]; }
  int16_t &Left(int i) { return left[(i + offset) & (NODES - 1)]; }
  int At(int i) const {
    const int o = offset;
    return right[(i - o) & (NODES - 1)] + left[(i + o) & (NODES - 1)];
  }
  static int16_t Clip(int v) { return constrain(v, -32767, 32767); }

  void Move() {
    int tension = value[0] * 10;
    Modulate(tension, 0, 0, 1000);
    phase += Speed(tension);
    if (phase >= 65536) {
      phase -= 65536;
      for (int k = 0; k < OUTS; ++k) before[k] = At(kPickup[k]);
      Step(Bounce(tension, value[1] * 10));
    }
    // Tra un passo e l'altro le uscite scivolano, senza gradini
    for (int k = 0; k < OUTS; ++k) {
      const int now = At(kPickup[k]);
      const int v = before[k] + (now - before[k]) * int(phase >> 4) / 4096;
      Out(k, constrain(v, -ONE, ONE) * THREE_VOLTS / ONE);
    }
  }

  void Step(int gain) {
    const int end = Right(NODES - 1);
    const int start = Left(0);
    const int soft = (end * 179 + last_end * 77) / 256; // gli angoli si arrotondano
    last_end = end;
    offset = (offset + 1) & (NODES - 1);
    Right(0) = Clip(-int(int64_t(start) * gain / 65536));
    Left(NODES - 1) = Clip(-int(int64_t(soft) * gain / 65536));
  }

  void NextPluck() {
    int point = value[2] * 10;
    Modulate(point, 1, 0, 1000);
    if (waiting & 1) {
      waiting &= ~1;
      up = true;
    } else if (waiting & 2) {
      waiting &= ~2;
      up = false;
      point = 1000 - point;
    } else {
      waiting &= ~4;
      up = random(2);
      point = 50 + random(901);
    }
    peak = constrain((point * (NODES - 1) + 500) / 1000, 4, NODES - 5);
    highest = 0;
    job = ADD;
    job_step = 0;
  }

  // Prima si somma il triangolo, poi, se la corda e' troppo tesa, la si riduce
  void WorkOnPluck() {
    const int from = job_step * CHUNK;
    ++job_step;
    if (job == ADD) {
      for (int i = from; i < from + CHUNK; ++i) {
        const int t = i < peak ? ONE / 2 * i / peak : ONE / 2 * (NODES - 1 - i) / (NODES - 1 - peak);
        Right(i) = Clip(Right(i) + (up ? t : -t));
        Left(i) = Clip(Left(i) + (up ? t : -t));
        highest = max(highest, abs(int(Right(i))));
        highest = max(highest, abs(int(Left(i))));
      }
      if (from + CHUNK < NODES) return;
      job_step = 0;
      // Ogni onda sotto la meta': cosi' la somma non supera mai ONE
      if (highest > ONE / 2) {
        job = SCALE;
        ratio = ONE / 2 * ONE / highest;
        last_end = last_end * ratio / ONE;
        return;
      }
    } else {
      for (int i = from; i < from + CHUNK; ++i) {
        Right(i) = Right(i) * ratio / ONE;
        Left(i) = Left(i) * ratio / ONE;
      }
      if (from + CHUNK < NODES) return;
      job_step = 0;
    }
    job = NONE;
    for (int k = 0; k < OUTS; ++k) before[k] = At(kPickup[k]); // attacco immediato
    if (waiting) NextPluck();
    else Move();
  }

  // La mano: la corda si spegne in circa 30 millesimi di secondo
  void Fade() {
    const int from = (job_step * CHUNK) % NODES;
    for (int i = from; i < from + CHUNK; ++i) {
      right[i] = right[i] * 7 / 8;
      left[i] = left[i] * 7 / 8;
    }
    last_end = last_end * 63 / 64;
    if (++job_step >= 512) job = NONE;
  }

  void Clear() {
    const int from = job_step * CHUNK;
    for (int i = from; i < from + CHUNK; ++i) right[i] = left[i] = 0;
    if (from + CHUNK < NODES) {
      ++job_step;
      return;
    }
    last_end = 0;
    NextPluck();
  }

  // Quanti passi dell'onda per chiamata (x65536): da 0,15 a 30 vibrazioni al secondo
  static uint32_t Speed(int tension) {
    const int i = min(tension / 50, 19);
    return kSpeed[i] + (kSpeed[i + 1] - kSpeed[i]) * (tension - i * 50) / 50;
  }
  // Quanto resta dell'onda a ogni rimbalzo (x65536): la corda si spegne in
  // un tempo simile a ogni tensione, al massimo 12 secondi. Se e' molto lenta serve
  // comunque che l'onda arrivi agli estremi
  static int Bounce(int tension, int brake) {
    const int e = 1957 + (brake * 1618 - tension * 1957) / 1000;
    const int i = constrain(e >> 6, 0, 56);
    return kBounce[i] + (int(kBounce[i + 1]) - int(kBounce[i])) * (e - i * 64) / 64;
  }

  void DrawText() const {
    static constexpr const char *kName[3] = {"TENSIONE", "FRENO", "PUNTO"};
    const int v = value[parameter];
    char number[4];
    int n = 0;
    if (v >= 100) number[n++] = '1';
    if (v >= 10) number[n++] = '0' + v / 10 % 10;
    number[n++] = '0' + v % 10;
    number[n] = 0;
    Print(kName[parameter], 1, 1);
    Print(number, 1, 8);
    gfxInvert(0, 7, n * 4 + 1, 7);
  }
  // Caratteri 3x5, piu' piccoli di quelli del modulo
  static void Print(const char *s, int x, int y) {
    static constexpr char kLetters[] = "EFINOPRSTU0123456789";
    static constexpr uint16_t kGlyph[] = {0x79A7, 0x79A4, 0x7497, 0x6B6D, 0x2B6A, 0x6BA4, 0x6BAD,
                                          0x388E, 0x7492, 0x5B6F, 0x7B6F, 0x2C97, 0x62A7, 0x628E,
                                          0x5BC9, 0x798E, 0x39AA, 0x7252, 0x7BEF, 0x7BCE};
    graphics.clearRect(x - 1, y - 1, strlen(s) * 4 + 1, 7);
    for (int c = 0; s[c]; ++c) {
      const char *at = strchr(kLetters, s[c]);
      if (!at) continue;
      const int bits = kGlyph[at - kLetters];
      for (int p = 0; p < 15; ++p)
        if (bits >> (14 - p) & 1) gfxPixel(x + c * 4 + p % 3, y + p / 3);
    }
  }

  static constexpr uint8_t kPickup[OUTS] = {13, 38, 75, 107};
  static constexpr uint16_t kSpeed[21] = {151,  197,  256,  334,  436,  568,   740,   965,   1257,  1638, 2135,
                                          2783, 3627, 4727, 6161, 8030, 10466, 13640, 17778, 23170, 30198};
  static constexpr uint16_t kBounce[58] = {
      64911, 64794, 64654, 64489, 64292, 64060, 63784, 63458, 63072, 62617, 62079, 61446, 60702, 59828, 58805,
      57612, 56224, 54617, 52765, 50645, 48235, 45517, 42483, 39138, 35501, 31613, 27539, 23373, 19231, 15249,
      11573, 8336,  5643,  3548,  2044,  1060,  486,   192,   64,    17,    4,     1};

  int value[3] = {45, 35, 20}; // Tensione, Freno, Punto
  int parameter = 0;
  volatile int text_ticks = 0;
  volatile bool by_hand = false;

  int16_t right[NODES] = {}, left[NODES] = {};
  volatile int offset = 0;
  int last_end = 0;
  uint32_t phase = 0;
  int before[OUTS] = {};

  Job job = NONE;
  int job_step = 0;
  int waiting = 0; // colpi in attesa, un bit per ingresso
  bool up = true;
  int peak = 64;
  int highest = 0;
  int ratio = ONE;
};

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr uint8_t Nervo::kPickup[];
constexpr uint16_t Nervo::kSpeed[];
constexpr uint16_t Nervo::kBounce[];

Nervo nervo_instance;

void NERVO_init() { nervo_instance.BaseStart(); }
static constexpr size_t NERVO_storageSize() { return sizeof(Nervo::Saved); }
static size_t NERVO_save(void *storage) {
  const Nervo::Saved s = nervo_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t NERVO_restore(const void *storage) {
  Nervo::Saved s;
  memcpy(&s, storage, sizeof(s));
  nervo_instance.Restore(s);
  return sizeof(s);
}
void NERVO_isr() { nervo_instance.BaseController(); }
void NERVO_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) nervo_instance.Resume();
}
void NERVO_loop() {}
void NERVO_menu() { nervo_instance.BaseView(); }
void NERVO_screensaver() { nervo_instance.DrawString(); }

void NERVO_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_R) nervo_instance.PluckByHand();
}
void NERVO_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) nervo_instance.TurnParameter(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) nervo_instance.TurnValue(event.value);
}

#endif // ENABLE_APP_NERVO
