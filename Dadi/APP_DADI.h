// Dadi: due dadi che strapazzano il suono, app a tutto schermo per O_C Phazerville (T32)
//
//   A ogni trigger i due dadi rotolano. Il sinistro dice cosa succede al suono, il destro in quanti
//   pezzi si divide il tempo tra un trigger e l'altro.
//     1 = taglia e balbetta: pezzi a caso, a velocita' a caso, e buchi
//     2 = ripete: ogni volta piu' acuto e piu' corto, finche' ronza (con 1: un'ottava sotto)
//     3 = strappa all'indietro, due volte per pezzo
//     4 = crolla fino a fermarsi, e intanto si accartoccia
//     5 = accelera fino a tre ottave sopra
//     6 = distrugge: pochi gradini che si ribaltano. Il dado destro dice quanto forte
//   Due numeri uguali aprono il riverbero. Dadi vuoti, solo il bordo = il suono passa pulito
//   Chance = quanto spesso i dadi colpiscono   Mix = quanto si sente   Reverb = quanto dura la coda
//   CV1 = il suono   CV2, CV3 = dado sinistro e destro: 1 V = uno ... 6 V = sei, a zero decide il caso
//   CV4 = Chance (6 V = tutto)
//   TR1 = tira i dadi   TR2 = tira un doppio   TR3, TR4 = ferma il dado sinistro, destro
//   A = strapazzato   B = pulito   C = la somma dei dadi, da 0 a 5 V   D = un trigger a ogni pezzo
//   Encoder sinistro = Chance   (premi: tira i dadi)
//   Encoder destro   = Mix o Reverb   (premi: cambia)
//   Pulsanti su e giu' = ferma e libera il dado sinistro, destro
//
// La memoria del suono e' la stessa di Grani e Nastro: aprire i Dadi cancella il nastro.
// Serve la lettura veloce degli ingressi (KeepFast e fast_value in OC_ADC, vedi isco.patch).
// Per attivarla: -DENABLE_APP_DADI in platformio.ini e in OC_apps.cpp
//   #include "APP_DADI.h"
//   DECLARE_APP('D','D', "Dadi", DADI),

#ifdef ENABLE_APP_DADI

#include "HSApplication.h"
#include "OC_ADC.h"
#include "APP_SUONO.h"

// Il suono: 32768 = 3 V. Tempi e distanze in campioni x 256
class Dadi : public HSApplication {
public:
  enum { CHANCE, MIX, REVERB, VALUES };
  struct Saved {
    uint8_t value[VALUES];
    uint8_t dice; // i due numeri: (sinistro - 1) * 6 + destro - 1
    uint8_t options; // dadi fermi, e parametro scelto
  };

  void Start() { Tail(); }
  void Resume() {
    if (Suono::Take('D')) memset(suono_cells, 0, SUONO_CELLS); // prima c'era un'altra app
  }

  void Controller() {
    if (text_ticks > 0) --text_ticks;
    ++ticks;
    OC::ADC::KeepFast();
    const int in = OC::ADC::fast_value(ADC_CHANNEL(0)) * 5 / 3;
    still += ((in * 256) - still) >> 8; // via la tensione continua

    const bool pair = Clock(1) || throw_pair, roll = Clock(0) || throw_dice;
    if (pair || roll) {
      throw_pair = throw_dice = false;
      Roll(pair, held[0] || Gate(2) ? left : Face(In(1)), held[1] || Gate(3) ? right : Face(In(2)),
           constrain(value[CHANCE] + In(3) * 100 / 9216, 0, 100));
    }
    const int dry = constrain(in - (still >> 8), -32767, 32767), wet = Tick(dry);
    Out(0, wet * THREE >> 15);
    Out(1, dry * THREE >> 15);
    Out(2, (left + right - 2) * 768);
  }

  void View() {
    DrawFigure();
    if (text_ticks > 0) DrawText();
  }
  void DrawFigure() {
    DrawDie(0);
    DrawDie(1);
  }

  void TurnValue(int which, int direction) {
    value[which] = constrain(value[which] + direction * 5, 0, 100);
    if (which == REVERB) Tail();
    Show(which);
  }
  void TurnRight(int direction) { TurnValue(parameter, direction); }
  void NextParameter() {
    parameter = parameter == MIX ? REVERB : MIX;
    Show(parameter);
  }
  void Throw() { throw_dice = true; }
  void Hold(int die) { held[die] = !held[die]; }

  Saved Save() const {
    Saved s;
    for (int i = 0; i < VALUES; ++i) s.value[i] = value[i];
    s.dice = (left - 1) * 6 + right - 1;
    s.options = held[0] | held[1] << 1 | (parameter == REVERB) << 2;
    return s;
  }
  void Restore(const Saved &s) {
    for (int i = 0; i < VALUES; ++i) value[i] = min(int(s.value[i]), 100);
    const int dice = min(int(s.dice), 35);
    left = dice / 6 + 1;
    right = dice % 6 + 1;
    held[0] = s.options & 1;
    held[1] = s.options >> 1 & 1;
    parameter = s.options & 4 ? REVERB : MIX;
    Tail();
  }

private:
  static constexpr int SECOND = 16667;
  static constexpr int THREE = 4608; // 3 V
  static constexpr int TEXT_TIME = SECOND * 5 / 2;
  static constexpr int ROOM = 19600;           // memoria del suono; il resto e' del riverbero
  static constexpr int LONGEST = 19000;        // il tempo piu' lungo tra due trigger
  static constexpr int PIECE = 9400 * 256;     // il pezzo piu' lungo
  static constexpr int SOFT = 2600;            // quanto si ripiega il suono, in millesimi
  static constexpr int ROLLING = SECOND * 26 / 100;

  // Un quarto di giro di seno
  static constexpr int16_t kSine[129] = {
      0, 402, 804, 1206, 1608, 2009, 2410, 2811, 3212, 3612, 4011, 4410,
      4808, 5205, 5602, 5998, 6393, 6786, 7179, 7571, 7962, 8351, 8739, 9126,
      9512, 9896, 10278, 10659, 11039, 11417, 11793, 12167, 12539, 12910, 13279, 13645,
      14010, 14372, 14732, 15090, 15446, 15800, 16151, 16499, 16846, 17189, 17530, 17869,
      18204, 18537, 18868, 19195, 19519, 19841, 20159, 20475, 20787, 21096, 21403, 21705,
      22005, 22301, 22594, 22884, 23170, 23452, 23731, 24007, 24279, 24547, 24811, 25072,
      25329, 25582, 25832, 26077, 26319, 26556, 26790, 27019, 27245, 27466, 27683, 27896,
      28105, 28310, 28510, 28706, 28898, 29085, 29268, 29447, 29621, 29791, 29956, 30117,
      30273, 30424, 30571, 30714, 30852, 30985, 31113, 31237, 31356, 31470, 31580, 31685,
      31785, 31880, 31971, 32057, 32137, 32213, 32285, 32351, 32412, 32469, 32521, 32567,
      32609, 32646, 32678, 32705, 32728, 32745, 32757, 32765, 32767};
  // 8 alla x, da 0 a 1, x 4096
  static constexpr uint16_t kEight[66] = {
      4096, 4231, 4371, 4515, 4664, 4819, 4978, 5142, 5312, 5487, 5668, 5856,
      6049, 6249, 6455, 6668, 6889, 7116, 7351, 7594, 7845, 8104, 8371, 8648,
      8933, 9228, 9533, 9848, 10173, 10509, 10856, 11215, 11585, 11968, 12363, 12771,
      13193, 13629, 14079, 14544, 15024, 15520, 16033, 16562, 17109, 17674, 18258, 18861,
      19484, 20127, 20792, 21479, 22188, 22921, 23678, 24460, 25268, 26102, 26964, 27855,
      28774, 29725, 30706, 31720, 32768, 33850};
  // Le ripetizioni: cinque semitoni in piu' ogni volta
  static constexpr uint16_t kUp[6] = {4096, 5468, 7298, 9742, 13004, 17358};
  // I pezzi a caso: velocita' x 2, sotto lo zero al contrario
  static constexpr int8_t kWild[6] = {-4, -2, 1, 2, 4, 6};
  // Distrugge: ogni quanti campioni, e i gradini (da dove comincia, quanto vale)
  static constexpr uint8_t kEvery[6] = {6, 11, 19, 32, 52, 84};
  static constexpr uint16_t kStair[6][7][2] = {
      {{186, 436}, {772, 1221}, {1825, 2634}, {3719, 5175}, {7128, 9746}, {13260, 17971}, {24291, 32767}},
      {{278, 697}, {1328, 2281}, {3719, 5888}, {9160, 14094}, {21539, 32767}, {65535, 32767}, {65535, 32767}},
      {{367, 980}, {2005, 3719}, {6585, 11374}, {19382, 32767}, {65535, 32767}, {65535, 32767}, {65535, 32767}},
      {{537, 1604}, {3719, 7917}, {16245, 32767}, {65535, 32767}, {65535, 32767}, {65535, 32767}, {65535, 32767}},
      {{980, 3719}, {11374, 32767}, {65535, 32767}, {65535, 32767}, {65535, 32767}, {65535, 32767}, {65535, 32767}},
      {{980, 3719}, {11374, 32767}, {65535, 32767}, {65535, 32767}, {65535, 32767}, {65535, 32767}, {65535, 32767}}};
  // Il riverbero: quattro linee
  static constexpr uint16_t kLine[5] = {0, 887, 2040, 3367, 4916};

  static int Sine(uint32_t phase) { // giro intero = 2^32, 32767 = 1
    uint32_t a = phase << 1 >> 1;
    if (a > 0x40000000u) a = 0x80000000u - a;
    const int i = a >> 23, f = a >> 8 & 32767;
    const int y = i > 127 ? 32767 : kSine[i] + ((kSine[i + 1] - kSine[i]) * f >> 15);
    return phase >> 31 ? -y : y;
  }
  // Oltre un certo punto il suono si ripiega su se stesso
  static int Fold(int x, int hard) { return Sine(uint32_t(x) * uint32_t(hard * 20861 / 1000)) * 27853 >> 15; }

  // ---- I dadi

  // Da volt a faccia; 0 = a caso
  static int Face(int cv) { return constrain((cv + 768) / 1536, 0, 6); }
  uint32_t Random() { return seed = seed * 1664525u + 1013904223u; }
  int Random(int n) { return uint64_t(Random()) * n >> 32; }

  void Roll(bool pair, int l, int r, int chance) {
    beat = constrain(age + 1, 400, LONGEST);
    age = 0;
    fresh = true;
    left = l ? l : Random(6) + 1;
    right = r ? r : Random(6) + 1;
    hit = uint64_t(Random()) * 100 < uint64_t(chance) << 32;
    if (pair) {
      right = left;
      hit = true;
    }
    on = hit;
    twins = hit && left == right;
    piece = min(beat * 256 / right, PIECE);
    inverse = 0xffffffffu / piece;
    number = 0;
    into = 0;
    if (on) Cut();
    for (int i = 0; i < 2; ++i) {
      if (held[i] || Gate(2 + i)) continue;
      rolled[i] = ticks;
      spin[i] = seed >> (8 + i * 8) & 255;
    }
  }
  // Comincia un pezzo nuovo
  void Cut() {
    const int lowest = max(0, int((int64_t(number + 1) * piece + (beat - ROOM + 64) * 256 + piece - 1) / piece));
    pick = lowest + Random(max(1, beat * 256 / piece + number - lowest));
    wild = kWild[Random(6)];
    cut_at = ticks;
    ClockOut(3);
  }

  // ---- Il suono

  // x: 32768 = 3 V. Restituisce il suono strapazzato
  int Tick(int x) {
    if (++front == ROOM) front = 0;
    suono_cells[front] = Suono::Encode(x);
    bool jump = fresh;
    if (!fresh) {
      if (age < 1 << 20) ++age;
      into += 256;
      if (into >= piece) {
        into -= piece;
        ++number;
        if (on) Cut();
      }
    }
    fresh = false;

    int y = x;
    if (on) {
      y = Mangle(x);
      if (!on) { // il trigger non arriva piu': si torna al suono pulito
        y = x;
        jump = true;
      }
    }
    y = x + (y - x) * value[MIX] / 100;
    if (jump) bump = ((last - clean) - (y - x)) * 256; // al cambio niente schiocchi
    y += bump >> 8;
    bump = int64_t(bump) * 60293 >> 16;
    last = y;
    clean = x;
    y = constrain(y, -32767, 32767);

    // Un doppio apre il riverbero; la coda poi resta da sola
    const int wet = value[REVERB] ? Echo(y) * 26 / 32 : 0;
    const int size = abs(wet) * 256;
    tail += (size - tail) >> (size > tail ? 7 : 10);
    if (!wet) return y;
    const int room = wet > 0 ? 32768 - y : 32768 + y; // la coda si prende solo il posto che c'e'
    return y + int(int64_t(wet) * room / (room + abs(wet)));
  }

  int Mangle(int x) {
    if (age > beat * 2 + SECOND) return Stop();
    const uint32_t part = uint32_t(into) * inverse; // a che punto e' il pezzo, 2^32 = finito
    int edge = min(int(into), piece - into);             // distanza dal bordo piu' vicino
    int back = 0, hard = SOFT;                      // quanto indietro si legge
    switch (left) {
      case 1: {
        const int z = abs(wild), q = piece / 4, v = into * z / 2 % q;
        back = (age + beat) * 256 - pick * piece - (wild < 0 ? q - v : v);
        edge = min(min(edge, min(v, q - v) * 2 / z), piece * 7 / 10 - into);
        break;
      }
      case 2: {
        const bool alone = right == 1;
        const int step = min(int(number), 5), q = max(150 * 256, piece >> (alone ? int((part >> 16) * 5 >> 16) : step));
        const int k = alone ? 2048 : kUp[step], v = int(int64_t(into) * k >> 12) % q;
        if (!alone && !number) { // la prima volta e' il suono dal vivo
          edge = piece - into;
          break;
        }
        back = alone ? into + piece - v : age * 256 - v;
        edge = min(edge, int(int64_t(min(v, q - v)) * 4096 / k));
        break;
      }
      case 3: {
        const int h = piece / 2, v = into >= h ? into - h : into, q = part << 1 >> 16;
        back = into + 256 + int(int64_t(piece) * ((19661u * q >> 16) + (45875u * (uint32_t(q) * q >> 16) >> 16)) >> 16);
        edge = min(edge, min(v, h - v));
        break;
      }
      case 4: {
        const uint32_t z = 65535 - (part >> 16), zz = z * z >> 16;
        back = into - int(int64_t(piece / 4) * (65536 - int(zz * zz >> 16)) >> 16);
        hard = SOFT + int((part >> 16) * 5000 >> 16);
        break;
      }
      case 5: {
        const int i = part >> 26, f = part >> 10 & 65535;
        const int k = kEight[i] + ((kEight[i + 1] - kEight[i]) * f >> 16), h = piece / 2;
        const int v = int(int64_t(piece) * (k - 4096) * 7880 >> 26) % h; // 7880 = 16384 / ln 8
        back = into + piece - v;
        edge = min(edge, int(int64_t(min(v, h - v)) * 4096 / k));
        break;
      }
      default:
        if (--wait <= 0 || !age) {
          wait = kEvery[right - 1];
          flip = !flip;
          const int a = abs(x);
          stair = 0;
          for (const auto &s : kStair[right - 1]) {
            if (a < s[0]) break;
            stair = s[1];
          }
          if ((x < 0) != flip) stair = -stair;
        }
        return stair;
    }
    const int gain = min(max(edge, 0), 6144) * 1365 >> 8; // 24 campioni per salire
    if (left == 2 && !back) return Fold(x, hard) * gain >> 15;
    if (back > (ROOM - 9) * 256) return Stop();
    back = max(back, 256);
    const int c = (back + 255) >> 8, f = c * 256 - back;
    int i = front - c;
    if (i < 0) i += ROOM;
    const int a = Suono::Decode(suono_cells[i]), b = Suono::Decode(suono_cells[i + 1 == ROOM ? 0 : i + 1]);
    return Fold(a + ((b - a) * f >> 8), hard) * gain >> 15;
  }
  int Stop() {
    on = false;
    return 0;
  }

  // Quattro linee che si mescolano, nella memoria del suono che resta
  int Echo(int y) {
    send += ((twins ? 1 << 20 : 0) - send) / 100;
    const int in = int(int64_t(y) * send >> 20) * 27 >> 6;
    int8_t *cell[4];
    int q[4], half = 0;
    for (int i = 0; i < 4; ++i) {
      if (++place[i] >= kLine[i + 1] - kLine[i]) place[i] = 0;
      cell[i] = &suono_cells[ROOM + kLine[i] + place[i]];
      q[i] = Suono::Decode(*cell[i]);
      half += q[i];
    }
    half >>= 1;
    for (int i = 0; i < 4; ++i) {
      int &l = low[i];
      l += (((q[i] - half) * loss[i] >> 11) - l) / 8 * 5; // loss: 32768 = non si spegne mai; low x 16
      const int v = (i & 1 ? -in : in) + l / 16;
      *cell[i] = abs(v) < 6 ? 0 : Suono::Encode(constrain(v, -32767, 32767)); // sotto questa soglia tace davvero
    }
    return q[0] - q[1] + q[2] - q[3];
  }
  // Quanto perde ogni linea a ogni giro, per durare da 0,4 a 6 secondi
  void Tail() {
    const float seconds = 0.4f * powf(15.0f, value[REVERB] / 100.0f);
    for (int i = 0; i < 4; ++i) loss[i] = 32768 * powf(10.0f, -3.0f * (kLine[i + 1] - kLine[i]) / (SECOND * seconds));
  }

  // ---- Lo schermo. Ogni dado sta in un quadrato di 64 pixel; i punti qui sono x 256

  typedef uint32_t Cell[64][2];
  static void Put(Cell &c, int x, int y, bool v) {
    if (v) c[y][x >> 5] |= 1u << (x & 31);
    else c[y][x >> 5] &= ~(1u << (x & 31));
  }
  static bool Get(const Cell &c, int x, int y) { return !((x | y) & ~63) && (c[y][x >> 5] >> (x & 31) & 1); }
  static uint32_t Angle(float radians) { return int32_t(int64_t(radians * 683565276.0f)); }

  struct Side {
    int face;
    float mid[3], u[3], v[3];
  };
  // Un cubo vero, visto da davanti: si riempiono solo le facce che guardano verso di noi
  static void Cube(Cell &cell, int front, const uint32_t (&turn)[3], float h, float cx, float cy, bool full) {
    const float k = 1 / 32767.0f;
    const float sx = Sine(turn[0]) * k, kx = Sine(turn[0] + 0x40000000u) * k, sy = Sine(turn[1]) * k,
                ky = Sine(turn[1] + 0x40000000u) * k, sz = Sine(turn[2]) * k, kz = Sine(turn[2] + 0x40000000u) * k;
    // Dove finiscono i tre assi del dado
    const float axis[3][3] = {
        {ky * kz, ky * sz, -sy},
        {sx * sy * kz - kx * sz, sx * sy * sz + kx * kz, sx * ky},
        {kx * sy * kz + sx * sz, kx * sy * sz - sx * kz, kx * ky},
    };
    const int a = front == 1 || front == 6 ? 2 : 1;
    int b = 1;
    while (b == front || b == 7 - front || b == a || b == 7 - a) ++b;
    // Per ogni faccia: numero, asse che guarda fuori, e i due assi dei bordi. Negativo = al contrario
    const int8_t kSides[6][4] = {{int8_t(front), 3, 1, 2}, {int8_t(7 - front), -3, -1, 2}, {int8_t(a), 1, -3, 2},
                                 {int8_t(7 - a), -1, 3, 2}, {int8_t(b), 2, 1, -3}, {int8_t(7 - b), -2, 1, 3}};
    int seen = 0;
    for (const auto &s : kSides) seen += (s[1] < 0 ? -1 : 1) * axis[abs(s[1]) - 1][2] > 0.02f;
    for (const auto &s : kSides) {
      const float *m = axis[abs(s[1]) - 1], *u = axis[abs(s[2]) - 1], *v = axis[abs(s[3]) - 1];
      const float ms = s[1] < 0 ? -1 : 1, us = s[2] < 0 ? -1 : 1, vs = s[3] < 0 ? -1 : 1;
      if (ms * m[2] <= 0.02f) continue;
      const float d = (u[0] * v[1] - u[1] * v[0]) * us * vs;
      if (fabsf(d) < 0.02f) continue;
      // Il rettangolo da guardare, e come cambiano le due coordinate della faccia da un pixel all'altro
      const float mx = cx + ms * m[0] * h, my = cy + ms * m[1] * h;
      const float wide = (fabsf(u[0]) + fabsf(v[0])) * h, tall = (fabsf(u[1]) + fabsf(v[1])) * h;
      const int x0 = max(0, int(mx - wide)), x1 = min(63, int(mx + wide) + 1);
      const int y0 = max(0, int(my - tall)), y1 = min(63, int(my + tall) + 1);
      const float q = 4096 / d;
      const int px = v[1] * vs * q, py = -v[0] * vs * q, rx = -u[1] * us * q, ry = u[0] * us * q;
      const int p0 = ((x0 - mx) * v[1] - (y0 - my) * v[0]) * vs * q, r0 = (u[0] * (y0 - my) - u[1] * (x0 - mx)) * us * q;
      const int H = h * 4096;
      for (int y = y0; y <= y1; ++y) {
        int p = p0 + (y - y0) * py, r = r0 + (y - y0) * ry;
        for (int x = x0; x <= x1; ++x, p += px, r += rx)
          if (abs(p) <= H && abs(r) <= H) Dot(cell, x, y, s[0], p >> 4, r >> 4, H >> 4, full, seen > 1);
      }
    }
  }
  // Un punto della faccia: p e r dal centro, h = mezzo lato, tutto x 256
  static void Dot(Cell &cell, int x, int y, int face, int p, int r, int h, bool full, bool many) {
    const int P = abs(p), R = abs(r), e = h * 3 / 10, a = P - (h - e), b = R - (h - e);
    bool edge = max(P, R) > h - 282;
    if (a > 0 && b > 0) { // l'angolo tondo
      const int far = a * a + b * b;
      if (far > e * e) return;
      const int in = max(0, e - 307);
      edge |= far > in * in;
    }
    bool v = full ? !(edge && many) : edge;
    // I punti neri stanno su una griglia di tre per tre
    static constexpr uint16_t kDots[7] = {0, 0020, 0401, 0421, 0505, 0525, 0555};
    const int gap = h * 13 / 25, i = p > gap / 2 ? 2 : p < -gap / 2 ? 0 : 1, j = r > gap / 2 ? 2 : r < -gap / 2 ? 0 : 1;
    if (kDots[face] >> (j * 3 + i) & 1) {
      const int dx = p - (i - 1) * gap, dy = r - (j - 1) * gap, far = dx * dx + dy * dy, w = h * 19 / 100;
      if (far < w * w) v = !full && far > (w - 282) * max(0, w - 282);
    }
    Put(cell, x, y, v);
  }

  void DrawDie(int i) {
    const uint32_t now = ticks;
    const float ms = 1000.0f / SECOND;
    const int face = i ? right : left, n = right, turn = min(int(number), 5);
    const float q = min(int(now - rolled[i]), ROLLING) * (1.0f / ROLLING), e = (1 - q) * (1 - q);
    const bool still_ = q >= 1, live = on && still_;
    const float u = live ? float(into) / piece : 0, since = (now - cut_at) * ms;
    float cx = 31.5f, cy = 32 - abs(Sine(Angle(q * 6.2832f))) * (1 - q) * (13 / 32767.0f), h = still_ ? 22 : 18 + 4 * q, more = 0;
    if (live && i) cy -= max(0.0f, 5 - since / 22);
    if (live && !i) {
      if (left == 2) {
        cx += Sine(Angle(since / 7)) * (5 + turn * 1.5f) / 32767 * max(0.0f, 1 - since / 170);
        cy -= turn * 1.5f;
        h = min(31, 22 + number * 2);
      } else if (left == 3) {
        const float w = u >= 0.5f ? u * 2 - 1 : u * 2;
        more = -6.2832f * w * w;
      } else if (left == 5) {
        const float w = (Eight(u) - 1) / 2.0794f * 2;
        h = 22 - 13 * (w - int(w));
        cy -= abs(Sine(Angle(6.2832f * (u + 1.5f * u * u)))) * (8 / 32767.0f);
        cx += (int(now >> 7 & 31) * 5 % 32 - 16) * u * 0.16f;
      }
    }
    const float lean = (spin[i] - 128) * (0.15f / 128);
    const uint32_t angle[3] = {Angle(e * 7 * (spin[i] & 1 ? 1 : -1)), Angle(e * 9), Angle(lean + e * 2 + more)};
    Cell cell = {};
    Cube(cell, face, angle, h, cx, cy, hit || !still_);

    // Il dado sinistro subisce quello che subisce il suono
    Cell made;
    for (int y = 0; y < 64; ++y) {
      int shift = 0, from = y;
      made[y][0] = cell[y][0];
      made[y][1] = cell[y][1];
      if (!live || i || left == 2 || left == 5) continue;
      if (left == 1) {
        const uint32_t k = (y >> 3) * 7919 + cut_at;
        shift = u < 0.7f ? int((k + int(u * 16) * 31) % 27) - 13 : int(k % 61) - 30;
      }
      const float z = left == 4 ? 1 - 0.9f * (1 - (1 - u) * (1 - u)) : 1, wide = 1 / (1 + 0.25f * u);
      const int block = left == 6 ? "\2\3\3\4\4\5"[n - 1] : 1;
      if (left == 4) from = int(55.5f - (55 - y) / z + 256) - 256;
      if (left == 6) from = y - y % block + block / 2;
      if (left == 3) {
        made[y][0] = ~cell[y][0];
        made[y][1] = ~cell[y][1];
        continue;
      }
      made[y][0] = made[y][1] = 0;
      const int start = left == 4 ? (31.5f - 31.5f * wide) * 65536 + 32768 : 0, step = wide * 65536;
      for (int x = 0; x < 64; ++x) {
        const int at = left == 4 ? (start + x * step) >> 16 : left == 6 ? x - x % block + block / 2 : x + shift;
        if (Get(cell, at, from)) Put(made, x, y, true);
      }
    }

    for (int y = 0; y < 64; ++y)
      for (int k = 0; k < 2; ++k)
        for (uint32_t w = made[y][k]; w; w &= w - 1) gfxPixel(i * 64 + k * 32 + __builtin_ctz(w), y);
    if (value[REVERB] && tail > 33000) Waves(made, i, now);
    if (held[i] || Gate(2 + i)) gfxRect(i * 64 + 22, 62, 20, 2);
  }
  static float Eight(float x) {
    const int at = x * 4096, i = at >> 6;
    return (kEight[i] + (kEight[i + 1] - kEight[i]) * (at & 63) / 64) * (1 / 4096.0f);
  }
  // La coda del riverbero: onde quadrate che si allargano, e passano dietro al dado
  void Waves(const Cell &die, int i, uint32_t now) {
    const int amp = min(4096, Root(tail >> 7) * 10); // 4096 = piena
    const int phase = (now % 7000) * 256 / 7000;
    for (int k = 0; k < 5; ++k) {
      if (k * 256 + phase > amp * 5 / 16) break;
      const int R = 22 + ((k * 256 + phase) * 9 >> 8), every = k + 2;
      for (int q = -R; q <= R; ++q) {
        if (k && (q + R) % every) continue;
        Spark(die, i, 31 + q, 32 - R);
        Spark(die, i, 31 + q, 32 + R);
        Spark(die, i, 31 - R, 32 + q);
        Spark(die, i, 32 + R, 32 + q);
      }
    }
  }
  static void Spark(const Cell &die, int i, int x, int y) {
    if ((x | y) & ~63) return;
    if (abs(x * 2 - 63) < 40 && abs(y - 32) < 20) return;
    for (int b = -2; b < 3; ++b)
      for (int a = -2; a < 3; ++a)
        if (Get(die, x + a, y + b)) return;
    gfxPixel(i * 64 + x, y);
  }
  static int Root(uint32_t v) {
    uint32_t r = 0;
    for (uint32_t bit = 1 << 15; bit; bit >>= 1)
      if ((r + bit) * (r + bit) <= v) r += bit;
    return r;
  }

  void Show(int which) {
    shown = which;
    text_ticks = TEXT_TIME;
  }
  void DrawText() const {
    static constexpr const char *kName[VALUES] = {"CHANCE", "MIX", "REVERB"};
    char word[4], *w = word;
    const int v = value[shown];
    if (v >= 100) *w++ = '0' + v / 100;
    if (v >= 10) *w++ = '0' + v / 10 % 10;
    *w++ = '0' + v % 10;
    *w = 0;
    Print(kName[shown], 46);
    gfxInvert(Print(word, 54) - 1, 53, strlen(word) * 4 + 1, 7);
  }
  // Caratteri 3x5 su fondo nero, in mezzo ai dadi
  static int Print(const char *s, int y) {
    static constexpr char kLetters[] = "0123456789ABCEHIMNRVX";
    static constexpr uint16_t kGlyph[] = {075557, 026227, 061247, 061216, 055711, 074616, 034652, 071122, 075757, 075716, 025755,
                                          065656, 034443, 074647, 055755, 072227, 057755, 065555, 065655, 055552, 055255};
    const int size = strlen(s), left_ = 65 - size * 2;
    graphics.clearRect(left_ - 2, y - 2, size * 4 + 3, 9);
    for (int c = 0; c < size; ++c) {
      const char *at = strchr(kLetters, s[c]);
      if (!at) continue;
      const int bits = kGlyph[at - kLetters];
      for (int p = 0; p < 15; ++p)
        if (bits >> (14 - p) & 1) gfxPixel(left_ + c * 4 + p % 3, y + p / 3);
    }
    return left_;
  }

  int value[VALUES] = {80, 100, 50};
  int parameter = MIX;
  volatile bool held[2] = {false, false};
  volatile bool throw_dice = false, throw_pair = false;
  volatile int text_ticks = 0;
  int shown = CHANCE;

  // I dadi
  volatile int left = 2, right = 4;
  volatile bool on = false, hit = true;
  bool twins = false, fresh = false, flip = false;
  uint32_t seed = 4242;
  int age = 0, beat = 9000;        // in campioni
  volatile int into = 0, number = 0;
  volatile int piece = 2250 * 256;
  uint32_t inverse = 7456;
  int pick = 0, wild = 2, wait = 0, stair = 0;

  // Il suono
  int front = 0, still = 0, last = 0, clean = 0, bump = 0;
  int send = 0, low[4] = {}, place[4] = {};
  volatile int loss[4] = {};
  volatile int tail = 0;

  // Lo schermo
  volatile uint32_t ticks = ROLLING, cut_at = 0;
  volatile uint32_t rolled[2] = {0, 0};
  volatile uint8_t spin[2] = {128, 128};
};

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr int16_t Dadi::kSine[129];
constexpr uint16_t Dadi::kEight[66];
constexpr uint16_t Dadi::kUp[6];
constexpr int8_t Dadi::kWild[6];
constexpr uint8_t Dadi::kEvery[6];
constexpr uint16_t Dadi::kStair[6][7][2];
constexpr uint16_t Dadi::kLine[5];
constexpr int Dadi::ROLLING;
constexpr int Dadi::PIECE;

Dadi dadi_instance;

void DADI_init() { dadi_instance.BaseStart(); }
static constexpr size_t DADI_storageSize() { return sizeof(Dadi::Saved); }
static size_t DADI_save(void *storage) {
  const Dadi::Saved s = dadi_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t DADI_restore(const void *storage) {
  Dadi::Saved s;
  memcpy(&s, storage, sizeof(s));
  dadi_instance.Restore(s);
  return sizeof(s);
}
void DADI_isr() { dadi_instance.BaseController(); }
void DADI_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) dadi_instance.Resume();
}
void DADI_loop() {}
void DADI_menu() { dadi_instance.BaseView(); }
void DADI_screensaver() { dadi_instance.DrawFigure(); }

void DADI_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_L) dadi_instance.Throw();
  if (event.control == OC::CONTROL_BUTTON_R) dadi_instance.NextParameter();
  if (event.control == OC::CONTROL_BUTTON_UP) dadi_instance.Hold(0);
  if (event.control == OC::CONTROL_BUTTON_DOWN) dadi_instance.Hold(1);
}
void DADI_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) dadi_instance.TurnValue(Dadi::CHANCE, event.value);
  if (event.control == OC::CONTROL_ENCODER_R) dadi_instance.TurnRight(event.value);
}

#endif // ENABLE_APP_DADI
