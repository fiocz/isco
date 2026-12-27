// La Mosca: una mosca vera dentro lo schermo, app a tutto schermo per O_C Phazerville (T32)
//
//   Vola dritta e gira di scatto, circa 90 gradi in 70 millesimi, come le mosche misurate dai biologi.
//   Si posa, cammina su tre zampe alla volta, si pulisce le zampe davanti, riparte.
//   Taglia = dal moscerino al moscone (battito d'ali da 440 a 80 al secondo)
//   Nervi  = quanto spesso gira     Volo = quanto corre     Sonno = quanto resta posata
//   A, B = dove si trova, orizzontale e verticale (+-3 V)
//   C = un trigger a ogni virata, atterraggio, decollo e passo; oppure un gate alto finche' vola
//   D = il ronzio
//   TR1 = scaccia   TR2 = posati
//   CV1 = Taglia, 1 V/oct sul ronzio   CV2 = Nervi   CV3 = Volo   CV4 = Sonno
//   I CV si sommano alla manopola (CV2-CV4: 6 V = tutta la corsa)
//   Encoder sinistro = quale parametro
//   Encoder destro   = il suo valore   (premi: C a scatti <-> C in volo)
//   Pulsante su = scaccia   giu' = posati
//   Le scritte si vedono solo quando tocchi un comando.
//
// Per attivarla: -DENABLE_APP_MOSCA in platformio.ini e in OC_apps.cpp
//   #include "APP_MOSCA.h"
//   DECLARE_APP('M','O', "La Mosca", MOSCA),

#ifdef ENABLE_APP_MOSCA

#include "HSApplication.h"
#include "tideslite.h"

class Mosca : public HSApplication {
public:
  enum { TAGLIA, NERVI, VOLO, SONNO, PARAMETERS };
  enum State { FLY, LANDING, STOP, WALK, GROOM };

  struct Saved {
    uint8_t size, nerves, speed, sleep;
    uint8_t mode; // bit 0 = C in volo, poi il parametro scelto
  };

  void Start() {}
  void Resume() {}

  void Controller() {
    if (text_ticks > 0) --text_ticks;
    if (Clock(0)) wants_scare = true;
    if (Clock(1)) wants_sit = true;

    // La mosca pensa circa mille volte al secondo; il suono si prepara al giro dopo, per dividere la fatica
    beat = (beat + 1) & 15;
    if (beat == 0) Think();
    if (beat == 1) Prepare();

    Buzz();
    if (pulse > 0) --pulse;
    Out(2, (gate ? InTheAir() : pulse > 0) ? 5 * 1536 : 0);
  }

  void Scare() { wants_scare = true; }
  void Sit() { wants_sit = true; }

  void View() {
    DrawFigure();
    if (text_ticks > 0) DrawText();
  }

  void TurnParameter(int direction) {
    parameter = (parameter + (direction > 0 ? 1 : PARAMETERS - 1)) % PARAMETERS;
    Show(TEXT_VALUE);
  }
  void TurnValue(int direction) {
    value[parameter] = constrain(value[parameter] + (direction > 0 ? 5 : -5), 0, 100);
    Show(TEXT_VALUE);
  }
  void ToggleGate() {
    gate = !gate;
    Show(TEXT_GATE);
  }

  Saved Save() const {
    return Saved{uint8_t(value[TAGLIA]), uint8_t(value[NERVI]), uint8_t(value[VOLO]), uint8_t(value[SONNO]),
                 uint8_t(parameter << 1 | (gate ? 1 : 0))};
  }
  void Restore(const Saved &s) {
    const int v[PARAMETERS] = {s.size, s.nerves, s.speed, s.sleep};
    for (int i = 0; i < PARAMETERS; ++i) value[i] = min(v[i], 100);
    gate = s.mode & 1;
    parameter = (s.mode >> 1) % PARAMETERS;
  }

  // La mosca vista da sopra, contro il vetro: piu' e' vicina piu' e' grande
  void DrawFigure() {
    Picture p;
    const int c = Cosine(heading), s = Sine(heading), st = state;
    const bool air = st <= LANDING;
    p.c = c;
    p.s = s;
    p.cx = 4161536 + int(int64_t(x) * 109 >> 9); // 63,5 + 54,5 x
    p.cy = 2064384 + int(int64_t(y) * 47 >> 8);  // 31,5 + 47 y
    p.scale = 7424 * (23593 + (shown_size * 18350 >> 15)) / (FULL + int(int64_t(z) * 36045 >> 24));
    p.left = (p.cx >> 16) - 32;
    p.top = (p.cy >> 16) - 32;
    memset(p.row, 0, sizeof(p.row));

    static constexpr int16_t kLeg[3][3] = {{819, 1802, 1475}, {328, 82, 2048}, {-82, -1720, 1720}};
    for (int k = -1; k <= 1; k += 2)
      for (int i = 0; i < 3; ++i) {
        const int body = kLeg[i][0];
        int u = kLeg[i][1], w = kLeg[i][2];
        if (air) {
          u = u / 2 - 492;
          w = w * 430 >> 10;
        } else if (st == WALK) { // tre zampe avanti mentre le altre tre spingono
          const uint32_t q = leg + ((i + (k > 0)) % 2 ? HALF : 0);
          const int up = (q < HALF ? q : 0u - q) >> 15; // 0..65536
          u += (up * 819 >> 16) - 410;
        } else if (st == GROOM && i == 0) {
          u = 2294 + (205 * Sine(rub + (k > 0 ? 0 : HALF)) >> 15);
          w = 205;
        }
        const int ku = (body + u) / 2 + (i == 0 ? 205 : i == 2 ? -82 : 0);
        const int kw = air ? w * 819 >> 10 : max(819, w * 737 >> 10);
        p.Segment(body, k * 328, ku, k * kw);
        p.Segment(ku, k * kw, u, k * w);
      }

    if (air) { // ali in volo: un ventaglio sfumato
      flicker ^= 1;
      const int step = 11744051 / p.scale; // 0,7 pixel
      for (int j = 0; j <= 26; ++j) {
        const uint32_t a = 739688812u + j * 31019208u; // da 62 gradi, a passi di 2,6
        const int ca = Cosine(a), sa = Sine(a);
        for (int far = 10486; far < 40632; far += step)
          for (int k = -1; k <= 1; k += 2) {
            const int r = far >> 4;
            int px, py;
            p.At(492 + (ca * r >> 15), k * (sa * r >> 15), px, py);
            if ((px + py + flicker) % 2 == 0 && (r > 2048 || (px + flicker) % 3 == 0)) p.Put(px, py, true);
          }
      }
    }
    p.Oval(-819, 1188, 717, false);
    p.Oval(-901, 1024, 573, true);
    p.Oval(492, 778, 655, false);
    p.Oval(492, 635, 532, true);
    p.Oval(1352, 369, 532, true);
    if (!air) // ali chiuse sulla schiena
      for (int k = -1; k <= 1; k += 2) {
        int px = 0, py = 0;
        for (int j = 0; j <= 22; ++j) {
          const uint32_t a = uint32_t(j) * 195225786u;
          const int e = 1229 * Cosine(a) >> 15, f = 430 * Sine(a) >> 15;
          int qx, qy;
          p.At(-1024 - (e * 3979 >> 12), k * (758 + (e * 974 >> 12)) + f, qx, qy);
          if (j) p.Line(px, py, qx, qy);
          px = qx;
          py = qy;
        }
      }

    for (int j = 0; j < 64; ++j) {
      const int sy = p.top + j;
      if (sy < 0 || sy > 63 || !p.row[j]) continue;
      for (int i = 0; i < 64; ++i) {
        const int sx = p.left + i;
        if (!(p.row[j] >> i & 1) || sx < 0 || sx > 127) continue;
        const int from = sx;
        while (i < 63 && (p.row[j] >> (i + 1) & 1) && p.left + i < 127) ++i;
        if (p.left + i == from) gfxPixel(from, sy);
        else gfxLine(from, sy, p.left + i, sy);
      }
    }
  }

private:
  // Unita': posizioni e velocita' x 2^24, tempi in secondi x 2^20, parametri x 2^15, angoli in giri x 2^32
  static constexpr int ONE = 1 << 24;
  static constexpr int FULL = 32768;
  static constexpr uint32_t HALF = 0x80000000u;
  static constexpr int WALL_X = ONE, WALL_Y = ONE / 2;
  static constexpr int DT = 1007;                 // 16 / 16667 secondi
  static constexpr int LONGEST = 164 << 20;       // il riposo piu' lungo
  static constexpr int PULSE = 167;               // 10 millesimi
  static constexpr int PITCH_440 = 8832, PITCH_SPAN = 3778;
  static constexpr int PITCH_MAX = 12187;         // 2000 Hz
  static constexpr int TEXT_TIME = 16667 * 5 / 2; // 2,5 secondi
  enum Text { TEXT_VALUE, TEXT_GATE };

  static constexpr int Rate(double v) { return int(v * 1073741824. + .5); } // costanti x 2^30
  static constexpr int Fix(double v) { return int(v * 16777216. + .5); }   // costanti x 2^24
  static constexpr int Seconds(double v) { return int(v * 1048576. + .5); }    // secondi
  static constexpr double STEP = 16 / 16667.;
  static int Part(int v, int k) { return int64_t(v) * k >> 30; }
  static int Times(int a, int b) { return int64_t(a) * b >> 24; }

  // Dadi
  uint32_t Dice() { return seed = seed * 1664525u + 1013904223u; }
  int Luck() { return Dice() >> 16; }         // da 0 a 1, x 2^16
  int Either() { return int(Dice() ^ HALF); } // da -1 a 1, x 2^31
  // Attesa casuale: tante brevi, poche lunghe
  int Wait(int mean) {
    const uint32_t d = 65536 - (uint32_t(Luck()) * 64225u >> 16);
    return int64_t(mean) * (int64_t((16 << 16) - Log2(d)) * 45426 >> 16) >> 16;
  }

  // ---- la mosca ----
  bool InTheAir() const { return state <= LANDING; }

  void Think() {
    int v[PARAMETERS];
    for (int i = 0; i < PARAMETERS; ++i) v[i] = (value[i] * FULL + 50) / 100;
    for (int i = 1; i < PARAMETERS; ++i) Modulate(v[i], i, 0, FULL);
    for (int i = 0; i < PARAMETERS; ++i) now[i] = v[i];
    const int cv = In(0);
    const int target = constrain(PITCH_440 - (v[TAGLIA] * PITCH_SPAN >> 15) + cv, 0, PITCH_MAX) << 8;
    pitch += (target - pitch) / 2;
    shown_size = constrain(v[TAGLIA] - cv * FULL / PITCH_SPAN, 0, FULL);
    seed += In(1); // il fruscio dell'ingresso rende ogni volo diverso

    bool jump = false;
    if (wants_scare) {
      wants_scare = false;
      if (state == FLY) {
        boost = ONE;
        left = 0;
      } else {
        TakeOff(ONE);
        jump = true;
      }
    }
    if (wants_sit) {
      wants_sit = false;
      if (state == FLY) Land();
      else if (state != LANDING) rest = min(rest + Seconds(2), LONGEST);
    }
    if (Live(v[NERVI], v[VOLO], v[SONNO]) || jump) pulse = PULSE;
  }

  // Un passo di vita; vero se e' successo qualcosa
  bool Live(int nerves, int speed, int sleep) {
    bool event = false;
    left -= DT;
    boost -= Part(boost, Rate(2.2 * STEP));
    if (InTheAir()) {
      if (aloft < Seconds(1)) aloft += DT;
      if (turn > 0) {
        heading += turn >= DT ? spin : int(int64_t(spin) * turn / DT);
        turn -= DT;
      } else {
        heading += int64_t(Either()) * 21179371 >> 32;
      }
      if (state == FLY) {
        // Da 0,25 a 6 mezzi schermi al secondo
        const int pace = Exp2((int64_t(speed) * 300481 >> 15) - 131072);
        int go = int64_t(pace) * cruise >> 16;
        go += Times(go, 2 * boost);
        if (turn > 0) go = Part(go, Rate(.6));
        velocity += Part(go - velocity, Rate(9 * STEP));
        // Vede il muro venirle incontro e gira prima di toccarlo
        if (turn <= 0 && (left <= 0 || Room(heading) < (Part(velocity, Rate(.11)) >> 9) + 1638)) {
          Veer(nerves);
          event = true;
        }
        if (sleep > 163) {
          const uint32_t chance = uint64_t(294506) * Exp2(int64_t(sleep) * 283243 >> 15) >> 16;
          if (Dice() < chance && aloft > Seconds(.3)) Land();
        }
        climb = int64_t(depth - z) * 7 >> 1;
        z += Part(climb, Rate(STEP));
      } else {
        velocity -= Part(velocity, Rate(6 * STEP));
        climb = -z * 9;
        z += Part(climb, Rate(STEP));
        if (left <= 0) {
          z = climb = velocity = 0;
          const int mean = (int64_t(Exp2(int64_t(sleep) * 348778 >> 15)) * (49152 - nerves) >> 11) * 7 / 10;
          rest = Wait(mean) + Seconds(.3);
          event = true;
          Choose();
          state = STOP;
          left = Seconds(.12) + (Luck() * 1229 >> 8);
        }
      }
    } else {
      rest -= DT;
      if (state == WALK) {
        velocity += Part(Fix(.22) + int(int64_t(speed) * Fix(.3) >> 15) - velocity, Rate(30 * STEP));
        heading += curve;
        const uint32_t before = leg;
        leg += 20615409 + (int64_t(speed) * 24738491 >> 15);
        if ((leg ^ before) & HALF) event = true; // un passo ogni mezzo giro
        if (Room(heading) < 2621) heading += curve > 0 ? WHEEL : -WHEEL;
      } else {
        velocity -= Part(velocity, Rate(40 * STEP));
      }
      if (state == GROOM) rub += 28861573;
      if (left <= 0) {
        if (rest <= 0) {
          TakeOff(Fix(.4));
          event = true;
        } else {
          Choose();
        }
      }
    }
    const int stride = Part(velocity, Rate(STEP));
    x += int64_t(Cosine(heading)) * stride >> 15;
    y += int64_t(Sine(heading)) * stride >> 15;
    if (abs(x) > WALL_X) {
      x = x > 0 ? WALL_X : -WALL_X;
      if (turn <= 0) heading = HALF - heading;
    }
    if (abs(y) > WALL_Y) {
      y = y > 0 ? WALL_Y : -WALL_Y;
      if (turn <= 0) heading = 0u - heading;
    }
    power += Part((InTheAir() ? ONE : 0) - power, Rate(45 * STEP));
    return event;
  }
  static constexpr int WHEEL = 5905997; // 9 radianti al secondo

  void Land() {
    state = LANDING;
    left = Seconds(.35);
    turn = 0;
  }
  // Ferma, a passeggio o a pulirsi
  void Choose() {
    const int r = Luck();
    state = r < 23593 ? STOP : r < 48497 ? WALK : GROOM;
    left = state == STOP   ? Seconds(.15) + Wait(Seconds(.5))
           : state == WALK ? Seconds(.2) + Wait(Seconds(.5))
                           : Seconds(.4) + Wait(Seconds(1));
    curve = int64_t(Either()) * 1968651 >> 31;
    rub = 0;
  }
  void TakeOff(int push) {
    state = FLY;
    aloft = 0;
    boost = push;
    heading += int64_t(Either()) * 820286350 >> 31; // fino a 1,2 radianti
    velocity = Fix(.4);
    depth = Fix(.3) + Luck() * 179;
    left = Seconds(.12) + (Luck() * 819 >> 8);
    turn = 0;
  }
  // Virata: circa 90 gradi in 70 millesimi, dalla parte con piu' spazio
  void Veer(int nerves) {
    const int first = Luck(), second = Luck();
    const uint32_t angle = 1073741824u + int64_t(first + second - 65536) * 7281;
    const int one = Room(heading + angle), other = Room(heading - angle);
    const bool right = min(one, other) < 11469 ? one > other : Luck() < 32768;
    turn = Seconds(.05) + (Luck() * 164 >> 8);
    spin = int64_t(angle) * DT / turn;
    if (!right) spin = -spin;
    // Tanti tratti brevi, pochi lunghi
    const int shortest = int64_t(Exp2(-(int64_t(nerves) * 251432 >> 15))) * Seconds(.6) >> 16;
    const uint32_t d = 65536 - (uint32_t(Luck()) * 63898u >> 16);
    left = turn + int((int64_t(shortest) << 16) / d);
    cruise = Fix(.6) + ((16 << 16) - Log2(d)) * 38;
    cruise += ((16 << 16) - Log2(d)) * 495 >> 10;
    const int deeper = depth + int(int64_t(Either()) * Fix(.45) >> 31);
    depth = constrain(deeper, 0, ONE);
  }
  // Quanto spazio c'e' davanti in una direzione, prima del bordo (x 2^15)
  int Room(uint32_t a) const {
    const int c = Cosine(a), s = Sine(a);
    uint32_t best = 9u << 15;
    if (c) best = min(best, (uint32_t(c > 0 ? WALL_X - x : WALL_X + x) >> 8 << 14) / uint32_t(abs(c)));
    if (s) best = min(best, (uint32_t(s > 0 ? WALL_Y - y : WALL_Y + y) >> 8 << 14) / uint32_t(abs(s)));
    return best;
  }

  // ---- il ronzio ----
  // Quello che del suono cambia piano
  void Prepare() {
    const bool up = InTheAir();
    // Il battito non sta mai fermo: vaga piano, spinge nelle virate e al decollo, cede quando le ali si fermano
    wander += Part(Either() >> 7, Rate(.03)) - Part(wander, Rate(.004));
    flutter += Part(Either() >> 7, Rate(.3)) - Part(flutter, Rate(.13));
    if (up && !was_up) push = ONE;
    push += Part((turn > 0 ? Fix(.75) : Part(boost, Rate(.8))) - push, push > Fix(.75) ? Rate(.02) : Rate(.05));
    was_up = up;

    int bend = ONE + Part(push, Rate(.19)) + Part(min(2 * ONE, velocity / 2), Rate(.04)) + Part(wander, Rate(.12)) +
               Part(flutter, Rate(.02)) - Part(climb, Rate(.04));
    bend = Times(bend, Fix(.62) + Part(power, Rate(.38)));
    wing_step = uint64_t(ComputePhaseIncrement((pitch + 128) >> 8)) * uint32_t(bend) >> 24;
    ring_step = min(uint64_t(wing_step) * 353894 >> 16, uint64_t(670014898)); // 5,4 volte, fino a 2600 Hz
    tick_step = min(uint64_t(wing_step) * 766771 >> 16, uint64_t(1108101562)); // 11,7 volte, fino a 4300 Hz

    // Chi ascolta sta davanti allo schermo, in basso.
    // Davanti alla mosca domina il battito, di lato l'ottava, dietro il soffio
    const int dx = -x >> 10, dy = (Fix(.95) - y) >> 10;
    const int face = constrain((dx * Cosine(heading) + dy * Sine(heading)) / Root(dx * dx + dy * dy), -FULL, FULL);
    const int side = FULL - (face * face >> 15);
    front += Part(Fix(.22) + abs(face) * 399 + (abs(face) * 92 >> 8) - front, Rate(.03));
    flank += Part(Fix(.3) + side * 358 + (side * 102 >> 8) - flank, Rate(.03));
    draft += Part(Fix(.12) + (face < 0 ? -face * 409 + (-face * 154 >> 8) : 0) - draft, Rate(.03));

    const int near = ONE - z;
    int loud = (int64_t(power) << 15) / (FULL + (int64_t(z) * 78643 >> 24));
    loud = Times(loud, ONE + Part(push, Rate(.3)));
    loud = Times(loud, ONE + Part(flutter, Rate(.3)));
    low = Part(Times(loud, front), Rate(.4)) >> 10;
    octave = Part(Times(loud, flank), Rate(.36)) >> 10;
    third = Part(loud, Rate(.17)) >> 10;
    snap = Part(Times(loud, (ONE + near) / 2), Rate(1.25)) >> 10;
    breath = Times(loud, draft) >> 10;
    // Da lontano e' piu' cupa
    const int open = near < 256 ? 0 : Exp2(int64_t(Log2(near) - (24 << 16)) * 7 / 5);
    cut = 32768 - (Exp2(-53465 - int(int64_t(open) * 178216 >> 16)) >> 1);
  }

  void Buzz() {
    smooth_x += Part(x - smooth_x, Rate(400 / 16667.));
    smooth_y += Part(y - smooth_y, Rate(400 / 16667.));

    // Ogni mezzo battito fa ripartire una vibrazione piu' acuta che si spegne subito
    const uint32_t before = wing;
    wing += wing_step;
    if ((wing ^ before) & HALF) {
      ring = tick = 0;
      // Il colpo in giu' e' piu' forte del ritorno
      kick = int64_t(wing & HALF ? 19661 : FULL) * (FULL + (int64_t(Either()) * 5505 >> 31)) >> 15;
    }
    ring += ring_step;
    tick += tick_step;
    const uint32_t q = wing << 1;
    const int q16 = q >> 16;
    const int shape = uint32_t(Exp2(-(int64_t(q16) * 340374 >> 16))) *
                          uint32_t(65536 - Exp2(-(int64_t(q16) * 5672908 >> 16))) >> 17;
    const int fade = Exp2(-(int64_t(q16) * 472743 >> 16)) >> 1;
    const int edge = Sine(ring + uint32_t(Sine(q) * 10430)) + (Sine(tick) * fade >> 16);
    hiss += ((Either() >> 16) - hiss) * 14746 >> 15;

    int64_t sum = int64_t(low) * Sine(wing) + int64_t(octave) * Sine(q + 615206197u) +
                  int64_t(third) * Sine(wing * 3 + 273424976u);
    sum += int64_t(snap) * ((kick * shape >> 15) * edge >> 15);
    const int down = int64_t(wing & HALF ? 19661 : FULL) * (65536 - q16) >> 16;
    sum += int64_t(breath) * (hiss * (11469 + (down * 21299 >> 15)) >> 15);

    const int raw = sum >> 9; // x 2^20
    soft_one += int64_t(raw - soft_one) * cut >> 15;
    soft_two += int64_t(soft_one - soft_two) * cut >> 15;

    Out(0, int64_t(smooth_x) * HSAPPLICATION_3V >> 24);
    Out(1, -int(int64_t(smooth_y) * HSAPPLICATION_3V >> 23));
    Out(3, Round(Part(soft_one, Rate(.495)) + Part(soft_two, Rate(.825))) * HSAPPLICATION_3V / 32767);
  }

  // ---- conti ----
  // Da -1 a 1, x 2^15
  static int Sine(uint32_t p) {
    const uint32_t half = p & 0x7fffffffu;
    const uint32_t q = half <= 0x40000000u ? half : 0x80000000u - half;
    const uint32_t i = q >> 24;
    const int a = kQuarterSine[i];
    const int v = a + (((kQuarterSine[i + 1] - a) * int(q >> 8 & 0xffff) + 32768) >> 16);
    return (p & HALF) ? -v : v;
  }
  static int Cosine(uint32_t p) { return Sine(p + 0x40000000u); }
  // Potenze e logaritmi in base 2, x 2^16
  static int Exp2(int v) {
    const int whole = v >> 16, i = v >> 11 & 31;
    if (whole < -17) return 0;
    const int m = kExp[i] + ((kExp[i + 1] - kExp[i]) * (v & 2047) >> 11);
    return whole >= 0 ? m << whole : m >> -whole;
  }
  static int Log2(uint32_t v) {
    const int e = 31 - __builtin_clz(v | 1);
    const uint32_t m = v << (31 - e);
    const int i = m >> 26 & 31;
    return (e << 16) + kLog[i] + ((kLog[i + 1] - kLog[i]) * int(m >> 10 & 0xffff) >> 16);
  }
  static int Root(uint32_t v) {
    uint32_t root = 0;
    for (uint32_t bit = 1u << 30; bit; bit >>= 2) {
      if (v >= root + bit) {
        v -= root + bit;
        root = (root >> 1) + bit;
      } else {
        root >>= 1;
      }
    }
    return root;
  }
  // Arrotonda i picchi (tanh): entra x 2^20, esce x 2^15
  static int Round(int v) {
    const int a = min(abs(v), (4 << 20) - 1), i = a >> 15;
    const int t = kRound[i] + ((kRound[i + 1] - kRound[i]) * (a & 32767) >> 15);
    return v < 0 ? -t : t;
  }

  // ---- lo schermo ----
  // Un foglio di 64x64 che segue la mosca. Le misure sono in lunghezze di mosca x 4096
  struct Picture {
    uint64_t row[64];
    int left, top, cx, cy, c, s, scale;

    void Put(int px, int py, bool on) {
      px -= left;
      py -= top;
      if (px < 0 || px > 63 || py < 0 || py > 63) return;
      const uint64_t bit = uint64_t(1) << px;
      row[py] = on ? row[py] | bit : row[py] & ~bit;
    }
    void At(int u, int w, int &px, int &py) const {
      px = (cx + (((u * c - w * s) >> 11) * scale >> 8) + 32768) >> 16;
      py = (cy + (((u * s + w * c) >> 11) * scale >> 8) + 32768) >> 16;
    }
    void Segment(int u0, int w0, int u1, int w1) {
      int x0, y0, x1, y1;
      At(u0, w0, x0, y0);
      At(u1, w1, x1, y1);
      Line(x0, y0, x1, y1);
    }
    void Line(int x0, int y0, int x1, int y1) {
      const int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
      int e = dx + dy;
      for (;;) {
        Put(x0, y0, true);
        if (x0 == x1 && y0 == y1) return;
        const int twice = 2 * e;
        if (twice >= dy) {
          e += dy;
          x0 += sx;
        }
        if (twice <= dx) {
          e += dx;
          y0 += sy;
        }
      }
    }
    // Ovale pieno sull'asse del corpo: centro, mezza lunghezza, mezza larghezza
    void Oval(int u, int a, int b, bool on) {
      const int reach = ((max(a, b) * scale + (1 << 20) - 1) >> 20) + 1;
      const int ia = (1 << 24) / (a * scale >> 12), ib = (1 << 24) / (b * scale >> 12);
      const int middle = u * scale >> 12;
      int mx, my;
      At(u, 0, mx, my);
      for (int py = my - reach; py <= my + reach; ++py)
        for (int px = mx - reach; px <= mx + reach; ++px) {
          const int dx = (px * 65536 - cx) >> 8, dy = (py * 65536 - cy) >> 8;
          const int du = (((dx * c + dy * s) >> 15) - middle) * ia >> 12;
          const int dw = ((dy * c - dx * s) >> 15) * ib >> 12;
          if (du * du + dw * dw <= 1 << 24) Put(px, py, on);
        }
    }
  };

  void Show(Text what) {
    text = what;
    text_ticks = TEXT_TIME;
  }

  void DrawText() const {
    static constexpr const char *kName[PARAMETERS] = {"TAGLIA", "NERVI", "VOLO", "SONNO"};
    if (text == TEXT_GATE) {
      Print(gate ? "C IN VOLO" : "C A SCATTI", 2, 2);
      return;
    }
    char word[4], *c = word;
    const int n = value[parameter];
    if (n >= 100) *c++ = '1';
    if (n >= 10) *c++ = '0' + n / 10 % 10;
    *c++ = '0' + n % 10;
    *c = 0;
    Print(kName[parameter], 2, 2);
    Print(word, 2, 10);
    gfxInvert(1, 9, strlen(word) * 4 + 1, 7);
  }
  // Caratteri 3x5, una cifra ottale per riga
  static void Print(const char *s, int x, int y) {
    static constexpr char kLetters[] = "ACEGILNORSTV0123456789";
    static constexpr uint16_t kGlyph[] = {
        025755, 034443, 074647, 034553, 072227, 044447, 065555, 025552, 065655, 034216, 072222, 055552,
        075557, 026227, 061247, 061216, 055711, 074616, 034652, 071122, 075757, 075716};
    graphics.clearRect(x - 2, y - 2, strlen(s) * 4 + 3, 9);
    for (int c = 0; s[c]; ++c) {
      const char *at = strchr(kLetters, s[c]);
      if (!at) continue;
      const int bits = kGlyph[at - kLetters];
      for (int p = 0; p < 15; ++p)
        if (bits >> (14 - p) & 1) gfxPixel(x + c * 4 + p % 3, y + p / 3);
    }
  }

  static constexpr int16_t kQuarterSine[66] = {
      0, 804, 1608, 2410, 3212, 4011, 4808, 5602, 6393, 7179, 7962,
      8739, 9512, 10278, 11039, 11793, 12539, 13279, 14010, 14732, 15446, 16151,
      16846, 17530, 18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594, 23170,
      23731, 24279, 24811, 25329, 25832, 26319, 26790, 27245, 27683, 28105, 28510,
      28898, 29268, 29621, 29956, 30273, 30571, 30852, 31113, 31356, 31580, 31785,
      31971, 32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757, 32767, 32767,
  };
  static constexpr int kExp[33] = {
      65536, 66971, 68438, 69936, 71468, 73032, 74632, 76266, 77936, 79642, 81386,
      83169, 84990, 86851, 88752, 90696, 92682, 94711, 96785, 98905, 101070, 103283,
      105545, 107856, 110218, 112631, 115098, 117618, 120194, 122825, 125515, 128263, 131072,
  };
  static constexpr int kLog[33] = {
      0, 2909, 5732, 8473, 11136, 13727, 16248, 18704, 21098, 23433, 25711,
      27936, 30109, 32234, 34312, 36346, 38336, 40286, 42196, 44068, 45904, 47705,
      49472, 51207, 52911, 54584, 56229, 57845, 59434, 60997, 62534, 64047, 65536,
  };
  static constexpr int16_t kRound[130] = {
      0, 1024, 2045, 3063, 4075, 5079, 6073, 7056, 8025, 8980, 9919,
      10840, 11743, 12625, 13486, 14326, 15143, 15936, 16706, 17452, 18173, 18870,
      19542, 20189, 20813, 21411, 21986, 22538, 23066, 23571, 24054, 24516, 24956,
      25376, 25776, 26157, 26519, 26864, 27191, 27502, 27797, 28076, 28341, 28592,
      28830, 29055, 29268, 29470, 29660, 29840, 30010, 30170, 30322, 30465, 30600,
      30727, 30847, 30960, 31067, 31167, 31262, 31351, 31435, 31515, 31589, 31659,
      31726, 31788, 31846, 31901, 31953, 32002, 32048, 32091, 32132, 32170, 32206,
      32240, 32271, 32301, 32329, 32356, 32381, 32404, 32426, 32447, 32466, 32484,
      32501, 32517, 32532, 32547, 32560, 32573, 32584, 32596, 32606, 32616, 32625,
      32634, 32642, 32649, 32657, 32663, 32670, 32676, 32681, 32686, 32691, 32696,
      32700, 32704, 32708, 32712, 32715, 32718, 32721, 32724, 32727, 32729, 32732,
      32734, 32736, 32738, 32740, 32741, 32743, 32745, 32746, 32747,
  };

  int value[PARAMETERS] = {50, 45, 40, 30};
  int now[PARAMETERS] = {0, 0, 0, 0};
  int parameter = 0;
  volatile bool gate = false;
  volatile bool wants_scare = false, wants_sit = false;

  // La mosca
  uint32_t seed = 20261227;
  volatile int state = FLY;
  volatile int x = 0, y = 0, z = ONE / 2;
  volatile uint32_t heading = 410138587u, leg = 0, rub = 0;
  int velocity = Fix(.8), climb = 0, depth = ONE / 2, boost = 0, cruise = ONE, power = ONE;
  int left = Seconds(.4), turn = 0, spin = 0, aloft = Seconds(1), rest = 0, curve = 0;

  // Il ronzio
  int beat = 15, pulse = 0;
  int pitch = (PITCH_440 - PITCH_SPAN / 2) << 8;
  volatile int shown_size = FULL / 2;
  int wander = 0, flutter = 0, push = 0, front = ONE, flank = ONE, draft = 0;
  bool was_up = false;
  int low = 0, octave = 0, third = 0, snap = 0, breath = 0, cut = 0;
  uint32_t wing = 0, wing_step = 0, ring = 0, ring_step = 0, tick = 0, tick_step = 0;
  int kick = FULL, hiss = 0, soft_one = 0, soft_two = 0, smooth_x = 0, smooth_y = 0;
  int flicker = 0;

  volatile int text = TEXT_VALUE;
  volatile int text_ticks = 0;
};

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr int16_t Mosca::kQuarterSine[];
constexpr int Mosca::kExp[];
constexpr int Mosca::kLog[];
constexpr int16_t Mosca::kRound[];

Mosca mosca_instance;

void MOSCA_init() { mosca_instance.BaseStart(); }
static constexpr size_t MOSCA_storageSize() { return sizeof(Mosca::Saved); }
static size_t MOSCA_save(void *storage) {
  const Mosca::Saved s = mosca_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t MOSCA_restore(const void *storage) {
  Mosca::Saved s;
  memcpy(&s, storage, sizeof(s));
  mosca_instance.Restore(s);
  return sizeof(s);
}
void MOSCA_isr() { mosca_instance.BaseController(); }
void MOSCA_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) mosca_instance.Resume();
}
void MOSCA_loop() {}
void MOSCA_menu() { mosca_instance.BaseView(); }
void MOSCA_screensaver() { mosca_instance.DrawFigure(); }

void MOSCA_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_R) mosca_instance.ToggleGate();
  if (event.control == OC::CONTROL_BUTTON_UP) mosca_instance.Scare();
  if (event.control == OC::CONTROL_BUTTON_DOWN) mosca_instance.Sit();
}
void MOSCA_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) mosca_instance.TurnParameter(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) mosca_instance.TurnValue(event.value);
}

#endif // ENABLE_APP_MOSCA
