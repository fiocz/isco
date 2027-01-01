// Colpo: percussioni a modelli fisici, app a tutto schermo per O_C Phazerville (T32)
//
//   Un battente colpisce un pezzo di materiale, che vibra in dieci modi diversi. Sullo schermo la
//   parola grande e' il materiale, e si piega come vibra il suono. Quella piccola e' il battente, e
//   la freccia indica il punto dove colpisce.
//   Corpo    = steel, plastic, wood, glass
//   Battente = felt, rubber, wood, steel: piu' e' duro, piu' il colpo e' brillante
//   Nota     = l'intonazione              Decay = da secco a lunghissimo
//   Punto    = dal centro al bordo        Forma = bar, plate, bell
//   Rimbalzo = il battente cade e rimbalza, sempre piu' fitto e piu' piano
//   Forza    = piano e' morbido e scuro, forte e' brillante
//   TR1 = colpo   TR2 = una mano ferma il pezzo, finche' il gate e' alto
//   CV1 = intonazione (1 V/oct)   CV2 = Punto   CV3 = Decay (6 V = tutto)   CV4 = Corpo (3 V = il prossimo)
//   A, B = il pezzo ascoltato da due punti   C = inviluppo, da 0 a 5 V   D = un trigger a ogni colpo
//   Encoder sinistro = Corpo         (premi: colpo)
//   Encoder destro   = il parametro  (premi: passa al prossimo)
//
// Per attivarla: -DENABLE_APP_COLPO in platformio.ini e in OC_apps.cpp
//   #include "APP_COLPO.h"
//   DECLARE_APP('C','P', "Colpo", COLPO),

#ifdef ENABLE_APP_COLPO

#include "HSApplication.h"

// Conti in numeri interi: il Teensy 3.2 non ha la virgola mobile. Le potenze si fanno coi logaritmi:
// un log2 in Q24 vuol dire che 1 << 24 vale il doppio.
class Colpo : public HSApplication {
public:
  static constexpr int MODES = 10;
  enum { BATTENTE, NOTA, DECAY, PUNTO, FORMA, RIMBALZO, FORZA, PARAMETERS };
  struct Saved {
    uint8_t body, parameter, value[PARAMETERS], spare;
  };

  void Start() {}
  void Resume() {}

  void Controller() {
    if (text_ticks > 0) --text_ticks;
    ++since;

    for (int i = 0; i < 4; ++i) smooth[i] += (In(i) * 256 - smooth[i]) >> (i ? 6 : 2);
    int cv = smooth[0] >> 8;
    if (abs(cv) < 16) cv = 0;
    // Quanto e' alta la nota rispetto alla frequenza dei campioni
    pitch = constrain((value[NOTA] - 69) * (ONE / 12) + cv * (ONE / 1536) - LOG_440, LOG_LOW, LOG_HIGH);
    spot = constrain(value[PUNTO] * FULL / 100 + (smooth[1] >> 8) * 32 / 9, 0, FULL);
    decay = constrain(value[DECAY] * FULL / 100 + (smooth[2] >> 8) * 32 / 9, 0, FULL);
    // CV4 cambia il materiale solo se e' un movimento vero
    const int want = body * 4608 + (smooth[3] >> 8);
    if (abs(want - chosen * 4608) > 2800) chosen = constrain((want + 2304 + 4608) / 4608 - 1, 0, 3);
    if (chosen != GLASS) scene = false;

    const bool hand = Gate(1);
    if (hand) wait = 0;
    const bool clock = Clock(0);
    if (scene) {
      request = false; // finche' il vetro e' rotto i colpi non contano
    } else if ((clock || request) && preparing < 0) {
      request = false;
      if (broken) Sweep();
      if (chosen == GLASS && value[FORZA] == 100) {
        Crash();
      } else {
        force = 0;
        gap = LOG_GAP;
        wait = 0;
        preparing = 0;
        Take();
      }
    }
    if (wait > 0 && --wait == MODES && preparing < 0) {
      preparing = 0;
      Take();
    }

    // Il colpo si prepara un modo alla volta, poi parte: in tutto meno di un millesimo
    if (preparing >= MODES) Fire();
    else if (preparing >= 0) Prepare(preparing++);
    else if (broken) Shards();
    else Tune(turn);
    if (++turn == MODES) {
      turn = 0;
      loud = min(sum, 1 << 30);
      sum = 0;
    }
    sum += Size(turn);

    // Chi frena: il battente finche' tocca, la mano, e un limite se i colpi si accumulano
    int keep = ONE30;
    if (hand) keep -= 8022780;
    if (loud > LIMIT) keep -= min((loud - LIMIT) >> 4, ONE30 / 8);
    int push = 0;
    if (left > 0) {
      push = single ? ONE30 : int(int64_t(Sine(wave)) * height >> 30);
      wave += wave_step;
      push += int64_t(int64_t(push) * kHiss[beat] >> 30) * (int(Random()) - ONE30) >> 30;
      left -= 65536;
      if (single) left = 0;
      if (left > 0) keep = int64_t(keep) * soft >> 30;
    }

    const int *other = broken ? side : kOther[form];
    int64_t a = 0, b = 0;
    for (int n = 0; n < MODES; ++n) {
      int x = (int64_t(turn_x[n]) * X[n] - int64_t(turn_y[n]) * Y[n] + HALF) >> 30;
      int y = (int64_t(turn_y[n]) * X[n] + int64_t(turn_x[n]) * Y[n] + HALF) >> 30;
      if (keep != ONE30) {
        x = int64_t(x) * keep >> 30;
        y = int64_t(y) * keep >> 30;
      }
      if (push) x += int64_t(push) * inject[n] >> 27;
      X[n] = x;
      Y[n] = y;
      a += y;
      b += int64_t(y) * other[n] >> 15;
    }
    if (crack) { // il crac: un soffio secco
      const int now = int(Random()) - ONE30, c = int64_t(now / 2 - hiss / 2) * crack >> 30;
      hiss = now;
      a += c;
      b += c - c / 5;
    }
    // La voce del battente
    const int vx = (int64_t(kVoiceTurn[beat][0]) * voice_x - int64_t(kVoiceTurn[beat][1]) * voice_y) >> 30;
    voice_y = (int64_t(kVoiceTurn[beat][1]) * voice_x + int64_t(kVoiceTurn[beat][0]) * voice_y) >> 30;
    voice_x = vx + (int64_t(push) * voice >> 30);

    Out(0, Soften(a + voice_y));
    Out(1, Soften(b + (int64_t(voice_y) * 13107 >> 14)));
    Out(2, min(FIVE, int(int64_t(loud) * (FIVE * 6 / 5) >> 27)));
  }

  void View() {
    DrawFigure();
    if (text_ticks > 0) DrawText();
  }

  // La parola si piega con i modi veri del suono, rallentati
  void DrawFigure() {
    if (drawn != breaks) {
      drawn = breaks;
      Smash();
    }
    if (scene) DrawPieces();
    else DrawWord();
    DrawBeater();
  }
  void DrawWord() {
    const int word = chosen, shape = value[FORMA];
    int amount[MODES];
    for (int n = 0; n < MODES; ++n) {
      const uint32_t angle = (since + 200) * ((24 + 9 * n) * 41013u); // radianti al secondo
      const int a = Size(n) >> 12;                                    // Q15
      int k = int64_t(a) * Sine(angle) >> 30;
      if (Shape(shape, n, struck) < 0) k = -k;
      amount[n] = a < 16 ? 0 : k * kLess[n] >> 14;
    }
    const int width = Width(word);
    for (int x = 0; x < 128; ++x) {
      uint64_t bits = kWord[word][x];
      if (!bits) continue;
      const int u = constrain((x - 64) * 65536 / width, -FULL, FULL);
      int bend = 0; // un pixel = 256
      for (int n = 0; n < MODES; ++n)
        if (amount[n]) bend += int64_t(amount[n]) * Shape(shape, n, u) * 9 >> 20;
      bend = constrain(bend, -2048, 2048) + Arch(shape, u);
      int y = 15 + constrain((bend + 128) >> 8, -9, 10);
      while (bits) { // a pezzi verticali interi
        while (!(bits & 1)) {
          bits >>= 1;
          ++y;
        }
        int tall = 0;
        while (bits & 1) {
          bits >>= 1;
          ++tall;
        }
        gfxRect(x, y, 1, tall);
        y += tall;
      }
    }
  }
  void DrawBeater() {
    const int shape = value[FORMA], u = spot * 24 / 25;
    const int twice = 64 * 2 + ((u * Width(chosen)) >> 15), at = twice >> 1, y = max(2, 2 + ((Arch(shape, u) + 128) >> 8));
    Print(kBeater[value[BATTENTE]], twice, y);
    // La freccia: la punta sta proprio dove colpisce, e a ogni colpo scende appena
    const uint32_t ago = since;
    const int dip = ago < SECOND * 10 / 100 ? 4 : ago < SECOND * 16 / 100 ? 3 : ago < SECOND * 22 / 100 ? 2 : ago < SECOND * 28 / 100 ? 1 : 0;
    for (int r = 0; r < 7; ++r) {
      const int half = r < 3 ? 0 : 5 - r; // prima l'astina, poi la punta
      graphics.clearRect(at - half - 1, y + 6 + dip + r, 2 * half + 3, 1);
      if (half >= 0) gfxRect(at - half, y + 6 + dip + r, 2 * half + 1, 1);
    }
  }

  void TurnBody(int direction) {
    body = constrain(body + (direction > 0 ? 1 : -1), 0, 3);
    text_ticks = 0; // basta la parola grande
  }
  void Hit() {
    if (Mend()) return;
    request = true;
    text_ticks = 0;
  }
  void TurnValue(int direction) {
    const int p = parameter;
    const int by = p == NOTA ? direction : p == BATTENTE || p == FORMA ? (direction > 0 ? 1 : -1) : direction * 4;
    value[p] = constrain(value[p] + by, Lowest(p), Highest(p));
    text_ticks = TEXT_TIME;
  }
  void NextParameter() {
    if (Mend()) return;
    parameter = (parameter + 1) % PARAMETERS;
    text_ticks = TEXT_TIME;
  }

  static int Lowest(int p) { return p == NOTA ? 24 : 0; }
  static int Highest(int p) { return p == NOTA ? 96 : p == BATTENTE ? 3 : p == FORMA ? 2 : 100; }
  Saved Save() const {
    Saved s;
    s.body = body;
    s.parameter = parameter;
    for (int i = 0; i < PARAMETERS; ++i) s.value[i] = value[i];
    s.spare = 0;
    return s;
  }
  void Restore(const Saved &s) {
    body = min(int(s.body), 3);
    chosen = body;
    parameter = min(int(s.parameter), PARAMETERS - 1);
    for (int i = 0; i < PARAMETERS; ++i) value[i] = constrain(int(s.value[i]), Lowest(i), Highest(i));
  }

private:
  static constexpr int GLASS = 3;
  static constexpr int FULL = 32768;
  static constexpr int ONE = 1 << 24;
  static constexpr int ONE30 = 1 << 30;
  static constexpr int HALF = 1 << 29;
  static constexpr int LIMIT = 5 << 26; // 2,5
  static constexpr int SECOND = 16667;
  static constexpr int TEXT_TIME = SECOND * 5 / 2;
  static constexpr int FIVE = 7680; // 5 V
  // Logaritmi delle frequenze divise per 16667 Hz, e altri
  static constexpr int LOG_440 = 87968767;   // col segno cambiato
  static constexpr int LOG_LOW = -168186672;   // 16 Hz
  static constexpr int LOG_HIGH = -29141931; // 5000 Hz
  static constexpr int LOG_100 = 111465410;
  static constexpr int LOG_GAP = 214298200;   // il primo rimbalzo, in campioni

  // Quanto si muove ogni modo dal centro al bordo, x 2^14: bar, plate, bell
  static constexpr int16_t kShape[3][MODES][65] = {
    {
      {
        -10715, -10678, -10624, -10554, -10467, -10363, -10243, -10105, -9952, -9782, -9595, -9393, -9174,
        -8940, -8690, -8425, -8145, -7849, -7539, -7215, -6876, -6524, -6158, -5780, -5388, -4984,
        -4567, -4139, -3700, -3250, -2789, -2318, -1837, -1347, -848, -340, 176, 699, 1230,
        1768, 2312, 2862, 3418, 3979, 4545, 5116, 5690, 6269, 6850, 7435, 8023, 8612,
        9204, 9798, 10393, 10990, 11587, 12185, 12784, 13384, 13984, 14584, 15184, 15784, 16384,
      },
      {
        161, -539, -1236, -1927, -2609, -3280, -3937, -4578, -5199, -5799, -6375, -6924, -7445,
        -7936, -8394, -8818, -9205, -9554, -9864, -10134, -10361, -10545, -10685, -10780, -10830, -10833,
        -10790, -10701, -10565, -10382, -10153, -9878, -9558, -9194, -8785, -8334, -7840, -7307, -6734,
        -6123, -5476, -4794, -4079, -3332, -2557, -1753, -924, -70, 805, 1701, 2614, 3544,
        4488, 5445, 6413, 7390, 8375, 9366, 10362, 11362, 12364, 13368, 14373, 15378, 16384,
      },
      {
        11619, 11579, 11454, 11246, 10955, 10584, 10136, 9614, 9022, 8364, 7646, 6873, 6050,
        5184, 4281, 3348, 2393, 1421, 442, -539, -1513, -2473, -3412, -4322, -5198, -6030,
        -6814, -7544, -8212, -8815, -9346, -9802, -10179, -10473, -10681, -10801, -10832, -10772, -10620,
        -10377, -10044, -9621, -9110, -8514, -7835, -7077, -6243, -5337, -4364, -3328, -2234, -1087,
        107, 1344, 2618, 3923, 5256, 6611, 7983, 9368, 10763, 12165, 13570, 14977, 16384,
      },
      {
        7, 1285, 2547, 3779, 4964, 6090, 7141, 8106, 8972, 9730, 10369, 10883, 11264,
        11509, 11614, 11579, 11403, 11090, 10642, 10066, 9369, 8559, 7646, 6643, 5560, 4412,
        3213, 1978, 722, -539, -1789, -3013, -4194, -5319, -6373, -7341, -8212, -8974, -9616,
        -10130, -10508, -10744, -10833, -10772, -10560, -10198, -9687, -9030, -8233, -7302, -6243, -5066,
        -3779, -2394, -919, 632, 2250, 3923, 5641, 7393, 9169, 10963, 12766, 14575, 16384,
      },
      {
        -11584, -11478, -11164, -10646, -9934, -9042, -7985, -6783, -5457, -4032, -2533, -988, 576,
        2129, 3644, 5092, 6449, 7689, 8789, 9730, 10494, 11069, 11443, 11610, 11566, 11314,
        10857, 10205, 9369, 8365, 7211, 5929, 4542, 3077, 1561, 21, -1513, -3013, -4450,
        -5797, -7029, -8121, -9052, -9802, -10357, -10704, -10833, -10738, -10418, -9874, -9110, -8136,
        -6963, -5603, -4074, -2394, -581, 1344, 3360, 5448, 7589, 9766, 11964, 14173, 16384,
      },
      {
        0, -1840, -3634, -5335, -6901, -8291, -9471, -10410, -11085, -11479, -11580, -11388, -10906,
        -10147, -9130, -7882, -6433, -4820, -3085, -1271, 576, 2408, 4180, 5845, 7363, 8695,
        9807, 10671, 11264, 11573, 11590, 11314, 10753, 9921, 8841, 7539, 6050, 4412, 2668,
        862, -957, -2744, -4450, -6030, -7443, -8650, -9616, -10315, -10725, -10829, -10620, -10097,
        -9265, -8136, -6729, -5066, -3175, -1087, 1165, 3547, 6028, 8575, 11163, 13771, 16384,
      },
      {
        11585, 11390, 10809, 9863, 8584, 7015, 5209, 3227, 1136, -994, -3090, -5081, -6901,
        -8487, -9787, -10756, -11361, -11583, -11413, -10857, -9935, -8676, -7124, -5331, -3358, -1271,
        860, 2962, 4964, 6800, 8406, 9730, 10726, 11361, 11615, 11478, 10955, 10066, 8841,
        7321, 5560, 3618, 1561, -539, -2609, -4576, -6373, -7934, -9202, -10130, -10681, -10829,
        -10560, -9874, -8780, -7302, -5471, -3328, -919, 1704, 4491, 7393, 10364, 13369, 16384,
      },
      {
        0, 2399, 4695, 6787, 8584, 10009, 11001, 11515, 11530, 11044, 10080, 8679, 6901,
        4825, 2539, 142, -2260, -4564, -6670, -8487, -9936, -10954, -11497, -11541, -11084, -10147,
        -8769, -7011, -4949, -2671, -278, 2129, 4444, 6567, 8406, 9882, 10932, 11509, 11590,
        11171, 10272, 8932, 7211, 5184, 2941, 582, -1789, -4066, -6146, -7934, -9346, -10315,
        -10790, -10738, -10148, -9030, -7412, -5337, -2866, -66, 2988, 6221, 9567, 12967, 16384,
      },
      {
        -11585, -11272, -10348, -8865, -6901, -4564, -1981, 710, 3363, 5834, 7989, 9711, 10908,
        11515, 11498, 10859, 9633, 7885, 5711, 3227, 569, -2120, -4694, -7014, -8955, -10410,
        -11303, -11583, -11236, -10281, -8769, -6783, -4429, -1834, 860, 3508, 5968, 8106, 9807,
        10979, 11560, 11518, 10857, 9614, 7857, 5684, 3213, 582, -2064, -4576, -6814, -8650,
        -9974, -10704, -10786, -10198, -8949, -7077, -4649, -1749, 1524, 5064, 8773, 12566, 16384,
      },
      {
        0, -2953, -5710, -8091, -9937, -11127, -11582, -11272, -10217, -8488, -6198, -3499, -568,
        2399, 5209, 7674, 9633, 10955, 11554, 11390, 10473, 8865, 6671, 4037, 1136, -1840,
        -4694, -7239, -9305, -10756, -11497, -11478, -10701, -9217, -7124, -4560, -1694, 1285, 4180,
        6800, 8972, 10555, 11443, 11579, 10955, 9614, 7646, 5184, 2393, -539, -3412, -6030,
        -8212, -9802, -10681, -10772, -10044, -8514, -6243, -3328, 107, 3923, 7983, 12165, 16384,
      },
    },
    {
      {
        983, 1029, 1103, 1195, 1301, 1417, 1543, 1678, 1821, 1971, 2128, 2292, 2461,
        2637, 2817, 3003, 3194, 3390, 3591, 3796, 4005, 4219, 4437, 4659, 4884, 5114,
        5347, 5584, 5824, 6068, 6315, 6565, 6819, 7076, 7336, 7599, 7865, 8134, 8406,
        8681, 8959, 9239, 9523, 9809, 10097, 10389, 10683, 10979, 11278, 11580, 11884, 12190,
        12499, 12810, 13124, 13440, 13758, 14078, 14401, 14726, 15053, 15383, 15714, 16048, 16384,
      },
      {
        16384, 16377, 16355, 16320, 16270, 16205, 16127, 16034, 15927, 15805, 15670, 15520, 15355,
        15177, 14984, 14777, 14555, 14319, 14069, 13805, 13526, 13233, 12926, 12605, 12269, 11919,
        11555, 11176, 10783, 10376, 9954, 9519, 9069, 8604, 8126, 7633, 7125, 6604, 6068,
        5518, 4954, 4375, 3782, 3175, 2553, 1917, 1267, 603, -76, -769, -1476, -2198,
        -2933, -3683, -4448, -5227, -6020, -6827, -7648, -8484, -9334, -10199, -11078, -11971, -12878,
      },
      {
        983, 986, 994, 1008, 1029, 1056, 1090, 1131, 1179, 1233, 1295, 1365, 1441,
        1525, 1616, 1715, 1821, 1935, 2056, 2185, 2322, 2466, 2619, 2779, 2946, 3122,
        3306, 3497, 3697, 3905, 4120, 4344, 4575, 4815, 5063, 5319, 5584, 5856, 6137,
        6426, 6723, 7028, 7342, 7664, 7995, 8334, 8681, 9036, 9400, 9773, 10154, 10543,
        10941, 11348, 11762, 12186, 12618, 13059, 13508, 13966, 14432, 14907, 15391, 15883, 16384,
      },
      {
        983, 1821, 2342, 2785, 3181, 3543, 3879, 4192, 4486, 4761, 5019, 5260, 5486,
        5696, 5891, 6071, 6235, 6385, 6518, 6637, 6740, 6826, 6897, 6952, 6990, 7012,
        7016, 7003, 6973, 6925, 6859, 6774, 6671, 6549, 6408, 6247, 6066, 5865, 5644,
        5402, 5139, 4855, 4549, 4221, 3871, 3498, 3103, 2684, 2242, 1776, 1287, 773,
        234, -330, -919, -1533, -2173, -2839, -3532, -4251, -4997, -5771, -6572, -7401, -8258,
      },
      {
        983, 983, 984, 986, 990, 995, 1003, 1014, 1029, 1046, 1068, 1094, 1125,
        1161, 1202, 1248, 1301, 1359, 1425, 1497, 1576, 1663, 1758, 1860, 1971, 2091,
        2219, 2357, 2505, 2662, 2829, 3006, 3194, 3393, 3604, 3825, 4058, 4304, 4561,
        4831, 5114, 5409, 5718, 6041, 6377, 6727, 7092, 7471, 7865, 8274, 8698, 9138,
        9594, 10066, 10554, 11058, 11580, 12118, 12674, 13247, 13838, 14447, 15074, 15720, 16384,
      },
      {
        983, 983, 983, 983, 984, 985, 987, 990, 994, 999, 1006, 1015, 1027,
        1041, 1058, 1079, 1103, 1132, 1165, 1203, 1246, 1295, 1350, 1412, 1480, 1557,
        1641, 1734, 1836, 1948, 2069, 2201, 2344, 2499, 2666, 2846, 3039, 3246, 3467,
        3704, 3956, 4224, 4509, 4812, 5133, 5472, 5831, 6210, 6610, 7031, 7474, 7940,
        8429, 8942, 9481, 10044, 10634, 11251, 11895, 12568, 13270, 14002, 14764, 15558, 16384,
      },
      {
        983, 1029, 1103, 1195, 1299, 1413, 1536, 1666, 1801, 1942, 2086, 2234, 2383,
        2534, 2686, 2837, 2987, 3136, 3281, 3424, 3563, 3696, 3825, 3946, 4061, 4168,
        4266, 4355, 4434, 4502, 4557, 4601, 4630, 4646, 4646, 4631, 4599, 4549, 4481,
        4393, 4286, 4157, 4006, 3833, 3635, 3414, 3166, 2893, 2592, 2262, 1904, 1515,
        1096, 644, 159, -360, -913, -1503, -2129, -2793, -3496, -4239, -5023, -5849, -6717,
      },
      {
        16384, 16365, 16309, 16215, 16084, 15917, 15713, 15474, 15200, 14891, 14550, 14176, 13772,
        13338, 12876, 12386, 11872, 11334, 10775, 10195, 9598, 8986, 8360, 7723, 7078, 6427,
        5773, 5118, 4466, 3820, 3182, 2556, 1946, 1354, 785, 242, -272, -751, -1193,
        -1592, -1946, -2249, -2497, -2685, -2810, -2865, -2846, -2748, -2566, -2295, -1929, -1464,
        -892, -209, 591, 1514, 2566, 3753, 5082, 6558, 8188, 9979, 11938, 14070, 16384,
      },
      {
        983, 986, 994, 1008, 1028, 1055, 1089, 1128, 1174, 1226, 1285, 1349, 1418,
        1494, 1574, 1659, 1748, 1841, 1937, 2037, 2139, 2243, 2348, 2454, 2560, 2665,
        2769, 2871, 2970, 3065, 3155, 3240, 3318, 3389, 3451, 3504, 3546, 3576, 3593,
        3596, 3584, 3555, 3508, 3442, 3355, 3246, 3113, 2956, 2772, 2559, 2317, 2044,
        1738, 1397, 1019, 603, 147, -351, -893, -1481, -2117, -2802, -3539, -4330, -5177,
      },
      {
        983, 983, 983, 983, 983, 983, 984, 984, 986, 987, 989, 992, 997,
        1002, 1009, 1018, 1029, 1042, 1058, 1077, 1099, 1126, 1157, 1192, 1233, 1280,
        1333, 1394, 1461, 1537, 1622, 1716, 1821, 1937, 2064, 2204, 2357, 2525, 2708,
        2906, 3122, 3356, 3609, 3881, 4175, 4491, 4831, 5194, 5584, 6000, 6444, 6918,
        7422, 7958, 8528, 9132, 9773, 10451, 11169, 11927, 12727, 13572, 14461, 15398, 16384,
      },
    },
    {
      {
        14746, 14750, 14758, 14768, 14779, 14792, 14805, 14820, 14835, 14851, 14867, 14885, 14903,
        14922, 14941, 14961, 14981, 15002, 15023, 15045, 15067, 15090, 15113, 15137, 15161, 15185,
        15210, 15235, 15261, 15287, 15313, 15339, 15366, 15394, 15421, 15449, 15478, 15506, 15535,
        15565, 15594, 15624, 15654, 15685, 15715, 15746, 15777, 15809, 15841, 15873, 15905, 15938,
        15971, 16004, 16037, 16071, 16105, 16139, 16173, 16208, 16242, 16277, 16313, 16348, 16384,
      },
      {
        1147, 1192, 1266, 1356, 1458, 1569, 1687, 1812, 1940, 2070, 2202, 2335, 2465,
        2594, 2719, 2838, 2952, 3058, 3156, 3243, 3319, 3383, 3433, 3468, 3487, 3488,
        3469, 3430, 3369, 3285, 3177, 3042, 2879, 2687, 2465, 2211, 1924, 1601, 1242,
        844, 407, -71, -592, -1158, -1770, -2429, -3138, -3898, -4710, -5577, -6499, -7480,
        -8520, -9621, -10785, -12014, -13309, -14673, -16106, -17611, -19190, -20845, -22577, -24388, -26280,
      },
      {
        -655, -653, -644, -628, -605, -575, -537, -492, -439, -378, -310, -233, -149,
        -56, 45, 154, 272, 398, 532, 675, 826, 986, 1154, 1331, 1517, 1711,
        1915, 2127, 2347, 2577, 2815, 3063, 3319, 3585, 3859, 4142, 4435, 4736, 5047,
        5366, 5695, 6033, 6380, 6737, 7102, 7477, 7861, 8255, 8657, 9070, 9491, 9922,
        10362, 10812, 11271, 11739, 12217, 12705, 13202, 13708, 14224, 14750, 15285, 15830, 16384,
      },
      {
        328, 330, 339, 354, 375, 402, 437, 477, 523, 575, 633, 695, 762,
        832, 906, 982, 1059, 1138, 1216, 1294, 1369, 1441, 1509, 1571, 1626, 1673,
        1710, 1736, 1749, 1748, 1730, 1694, 1639, 1561, 1460, 1333, 1178, 993, 776,
        524, 234, -95, -466, -882, -1346, -1859, -2426, -3049, -3731, -4475, -5284, -6161,
        -7110, -8134, -9236, -10420, -11689, -13047, -14497, -16044, -17692, -19443, -21303, -23274, -25362,
      },
      {
        328, 328, 329, 331, 335, 340, 349, 360, 375, 394, 416, 444, 476,
        513, 555, 604, 659, 720, 788, 863, 946, 1037, 1135, 1242, 1358, 1483,
        1617, 1760, 1914, 2078, 2252, 2437, 2633, 2841, 3060, 3291, 3534, 3790, 4058,
        4339, 4634, 4942, 5264, 5601, 5951, 6316, 6697, 7092, 7503, 7929, 8371, 8830,
        9305, 9797, 10306, 10832, 11375, 11937, 12516, 13113, 13730, 14364, 15018, 15691, 16384,
      },
      {
        -328, -328, -327, -325, -321, -315, -306, -295, -280, -262, -241, -216, -187,
        -154, -118, -78, -35, 11, 61, 112, 165, 219, 274, 329, 383, 434,
        483, 527, 565, 596, 619, 632, 632, 619, 590, 543, 475, 385, 270,
        127, -48, -255, -500, -785, -1114, -1490, -1918, -2400, -2941, -3546, -4219, -4965,
        -5788, -6693, -7687, -8773, -9958, -11247, -12647, -14163, -15802, -17571, -19476, -21525, -23724,
      },
      {
        164, 164, 164, 164, 165, 166, 168, 171, 175, 181, 188, 198, 210,
        225, 243, 265, 291, 321, 355, 395, 441, 492, 550, 615, 688, 768,
        857, 955, 1062, 1180, 1308, 1447, 1598, 1761, 1936, 2126, 2329, 2547, 2780,
        3029, 3294, 3577, 3877, 4196, 4534, 4892, 5270, 5669, 6090, 6533, 7000, 7491,
        8006, 8547, 9113, 9707, 10328, 10978, 11657, 12365, 13104, 13875, 14678, 15514, 16384,
      },
      {
        164, 164, 164, 164, 164, 164, 165, 165, 166, 168, 171, 174, 178,
        184, 191, 200, 212, 226, 243, 263, 286, 314, 347, 384, 427, 477,
        533, 596, 668, 748, 837, 936, 1046, 1168, 1302, 1450, 1611, 1788, 1980,
        2190, 2417, 2663, 2929, 3216, 3526, 3859, 4216, 4599, 5009, 5447, 5915, 6414,
        6945, 7510, 8110, 8747, 9421, 10136, 10891, 11690, 12533, 13422, 14359, 15346, 16384,
      },
      {
        164, 164, 164, 164, 164, 164, 164, 164, 164, 165, 166, 167, 168,
        170, 173, 177, 182, 188, 196, 206, 218, 233, 250, 272, 297, 326,
        360, 400, 446, 499, 560, 629, 707, 796, 895, 1007, 1131, 1270, 1425,
        1596, 1785, 1994, 2223, 2475, 2750, 3051, 3380, 3737, 4125, 4546, 5003, 5496,
        6028, 6601, 7219, 7883, 8595, 9359, 10177, 11052, 11986, 12984, 14047, 15179, 16384,
      },
      {
        164, 164, 164, 164, 164, 164, 164, 164, 164, 164, 164, 165, 165,
        166, 167, 169, 171, 174, 177, 182, 188, 195, 205, 216, 231, 248,
        268, 293, 322, 357, 397, 444, 498, 561, 633, 716, 811, 918, 1039,
        1176, 1331, 1504, 1697, 1913, 2154, 2420, 2716, 3043, 3403, 3799, 4235, 4712,
        5235, 5805, 6428, 7106, 7843, 8643, 9510, 10449, 11464, 12560, 13742, 15015, 16384,
      },
    },
  };
  // Modi che a sinistra si muovono al contrario, un bit per modo
  static constexpr uint16_t kOdd[3] = {682,300,332};
  // Frequenza dei modi rispetto alla nota, log2 in Q24
  static constexpr int kRatio[3][MODES] = {
      {0, 24537952, 40836208, 53001654, 62715235, 70802790, 77726322, 83787549, 89165812, 94000802},
      {0, 13252958, 20452954, 32978838, 34211065, 44549411, 46075482, 48247583, 55901546, 58904166},
      {-16777216, 0, 4412985, 9814042, 16777216, 22371138, 26671805, 34561860, 40952382, 46397974},
  };
  // Quanto ogni modo arriva all'altro ascolto, l'uscita B, in Q15
  static constexpr int kOther[3][MODES] = {
      {24989, 28397, 32692, -32768, 29320, 23299, 28838, -32768, 32768, 30939},
      {31453, 27868, 29299, -27954, 27758, 26656, 27087, -24702, 26384, 25867},
      {32768, 23467, 28303, -23255, 27294, 22949, 26017, -25186, 24591, 24166},
  };
  // Quanto contano i modi acuti: (n + 1) alla 0,3, e alla 1,1 per glass che e' piu' sottile. Poi alla -0,3; x 2^14
  static constexpr int kWeight[2][MODES] = {
      {16384, 20171, 22780, 24834, 26553, 28046, 29373, 30574, 31673, 32690},
      {16384, 35120, 54860, 75281, 96225, 117594, 139325, 161369, 183691, 206262},
  };
  static constexpr uint16_t kLess[MODES] = {16384, 13308, 11784, 10809, 10109, 9571, 9139, 8780, 8475, 8211};
  // I corpi: smorzamento di tutto (Q16) e degli acuti (Q16, per 16667 Hz)
  static constexpr int kLoss[4] = {14418, 209715, 98304, 327680};
  static constexpr int kDull[4] = {382301, 22938059, 6772189, 655373};
  // Quanto si toccano, in campioni (log2 in Q24): una riga per battente, una colonna per corpo
  static constexpr int kTouch[4][4] = {
      {99101663, 103362896, 101518361, 96416631},
      {74447791, 78709024, 76864489, 71762759},
      {43368958, 47630191, 45785655, 40683926},
      {6963658, 11224891, 9380355, 4278625},
  };
  // Quanta forza resta dopo un rimbalzo (log2 in Q24)
  static constexpr int kBack[4][4] = {
      {-4997165, -5818716, -5439513, -4567893},
      {-2198879, -3020430, -2641227, -1769607},
      {-3286644, -4108195, -3728992, -2857372},
      {-2655125, -3476676, -3097473, -2225853},
  };
  // Fruscio e voce propria dei battenti: forza, e quanto gira a ogni campione (Q30)
  static constexpr int kHiss[4] = {53687091, 85899346, 268435456, 107374182};
  static constexpr int kVoice[4] = {0, 0, 21474836, 14763950};
  static constexpr int kVoiceTurn[4][2] = {{0, 0}, {0, 0}, {838730290, 650568176}, {-368998939, 1005193922}};
  // Le parole in corsivo, disegnate a mano: una colonna per numero, il bit 0 e' in alto
  static constexpr uint64_t kWord[4][128] = {
    {
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x1e0000000ull, 0x7f8000000ull, 0x7fc000000ull, 0xff8000000ull, 0xe00000000ull, 0x1e00000000ull, 0x1c00000000ull,
        0x1c00000000ull, 0x1c00000000ull, 0x3c00000000ull, 0x3c00000000ull, 0x3c00000000ull, 0x3c00000000ull, 0x3c00000000ull, 0x1c00000fe0ull,
        0x1c00003ff0ull, 0x1e0000fff8ull, 0xe0001f87cull, 0xf0003f01eull, 0x70007c01full, 0x7800f800full, 0x3c01f0007ull, 0x3e03e0007ull,
        0x3fefc0003ull, 0x7fff80003ull, 0x7bff00003ull, 0x3c7c00003ull, 0x1e0000003ull, 0xf0000003, 0x78000003, 0x3e00c007,
        0x1f01c01f, 0xfc1e3ff, 0xfffe1e3feull, 0x1ffff9e3f0ull, 0x1fffffe000ull, 0x3c0fffe000ull, 0x3c00fff000ull, 0x3c000ffe00ull,
        0x1c0001ff80ull, 0x1c0000fff0ull, 0x1e0000e7f0ull, 0xe0000f0f0ull, 0xf0000f000ull, 0x70000f000ull, 0x700007000ull, 0x780007000ull,
        0x380007000ull, 0x3c0006000ull, 0x3fe000000ull, 0x7ff800000ull, 0xfffc00000ull, 0x1fe7e00000ull, 0x1cf1f00000ull, 0x3cf0780000ull,
        0x3c783c0000ull, 0x3c3c3c0000ull, 0x3c3c1e0000ull, 0x1c1e1e0000ull, 0x1c0f1e0000ull, 0x1e0fbe0000ull, 0x1e07fc0000ull, 0xe03f80000ull,
        0xe00f00000ull, 0xf00000000ull, 0x700000000ull, 0x700000000ull, 0x780000000ull, 0x380000000ull, 0x380000000ull, 0x3fc000000ull,
        0x7ff000000ull, 0xfffc00000ull, 0x1fefe00000ull, 0x1ee1f00000ull, 0x3cf0f80000ull, 0x3c78780000ull, 0x3c783c0000ull, 0x3c3c1e0000ull,
        0x1c1e1e0000ull, 0x1c1f0e0000ull, 0x1c0f9e0000ull, 0x1e07fc0000ull, 0xe03f80000ull, 0xe01f00000ull, 0xf00000000ull, 0x700000000ull,
        0x780000000ull, 0x7c0000000ull, 0x3c0000000ull, 0x1e0000000ull, 0xf0000000, 0x78000000, 0x7c000000, 0xfff000000ull,
        0x1ffff00000ull, 0x1fffff0000ull, 0x3c07fff000ull, 0x3c03fffe00ull, 0x3c01f1ff80ull, 0x1c00fc3fe0ull, 0x1c003e07f8ull, 0x1e001f80fcull,
        0xe000fc03eull, 0xf0003f01full, 0x70001fc0full, 0x700007f87ull, 0x1fff, 0xfff, 0x1fe, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    },
    {
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x1e00003800ull, 0x3f80003c00ull, 0x1fe0003f00ull, 0x7fc001f80ull, 0xff8007e0, 0x3fe001f0, 0x7fe00f0,
        0x1ffc078, 0x7ffc78, 0x7fffb8, 0x387ffc, 0x380ffc, 0x3800dc, 0x3c001c, 0x7003c001cull,
        0x7801c001cull, 0x7c01e001cull, 0x3e00f003cull, 0x1f00f8038ull, 0xf807c078, 0xffe03f1f0ull, 0x1ffff1ffe0ull, 0x3fffff7fc0ull,
        0x3c0fffff00ull, 0x3c07fffe00ull, 0x3c01f9ff80ull, 0x1e00fe1fe0ull, 0x1e003f03f0ull, 0xf000fe0f8ull, 0xf8007f87cull, 0x7c001fffcull,
        0x3e0007ffcull, 0x7fc000ff8ull, 0x1fff000000ull, 0x1fff800000ull, 0x3c07c00000ull, 0x3c01e00000ull, 0x3c00f00000ull, 0x1e00780000ull,
        0xf80780000ull, 0x7c0380000ull, 0x3f0380000ull, 0xffe780000ull, 0x1ffff00000ull, 0x3ffff00000ull, 0x3c0ff80000ull, 0x1c00f80000ull,
        0x1e00000000ull, 0xf00000000ull, 0xf80000000ull, 0x7c0000000ull, 0x3e0000000ull, 0xff0000000ull, 0xef8000000ull, 0x1e7c000000ull,
        0x1e3f000000ull, 0x1c1fc00000ull, 0x1c07f00000ull, 0x1c01fc0000ull, 0x1e07fe0000ull, 0x1f1ffe0000ull, 0x1ffffc0000ull, 0xffe000000ull,
        0xff8000000ull, 0xf00000000ull, 0xf80000000ull, 0x7c0000000ull, 0x3e0000000ull, 0x1f8000000ull, 0x7c030000, 0x3f078000,
        0xfffc78000ull, 0x1ffff38000ull, 0x1fffff8000ull, 0x3c3fffc000ull, 0x3c01fff800ull, 0x1c000fff00ull, 0x1e0003ff80ull, 0x1e0003df80ull,
        0xf0003c380ull, 0xf8001c000ull, 0x7c001c000ull, 0x3e001c000ull, 0x1f001c000ull, 0x3fc000000ull, 0xffe000000ull, 0x1fffc00000ull,
        0x3ffff00000ull, 0x3c0ff80000ull, 0x1c00f80000ull, 0x1e00103000ull, 0x1e00007800ull, 0xf00007800ull, 0x780003800ull, 0x7c0000000ull,
        0x3e0000000ull, 0x7fc000000ull, 0xfff000000ull, 0x1fff800000ull, 0x1e07c00000ull, 0x3c01e00000ull, 0x3c00f00000ull, 0x3c00700000ull,
        0x1c00780000ull, 0x1e00380000ull, 0xe00380000ull, 0xf01f80000ull, 0xf03f80000ull, 0x783e00000ull, 0x701000000ull, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    },
    {
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0xc0, 0x1e0, 0x1f0, 0x3c0000f8,
        0x7ffe0007cull, 0x1ffffe001eull, 0x3ffffff00full, 0x3c003fffffull, 0x1e0003ffffull, 0x1f00003ffeull, 0xfc0000000ull, 0x3e0000000ull,
        0x1f8000000ull, 0xfc000000, 0x3f000000, 0x1fc00000, 0x7f00000, 0x3fffe0000ull, 0xfffff8000ull, 0x1fffffe000ull,
        0x3f01fff800ull, 0x3c000ffe00ull, 0x1e0000fe00ull, 0xf80000e00ull, 0x7c0000000ull, 0x3e0000000ull, 0x1f8000000ull, 0x7e000000,
        0x3f000000, 0xfc00000, 0x7f80000, 0x1fe0000, 0x7f8000, 0x1fe000, 0x3fc00, 0xff00,
        0x1e0003fc0ull, 0x7fe000ff8ull, 0xfff8001feull, 0x1fffc0007full, 0x1c07e0001full, 0x3c01e00006ull, 0x3c00f00000ull, 0x3c00700000ull,
        0x1c00780000ull, 0x1e00380000ull, 0xf003c0000ull, 0xf001c0000ull, 0x7801e0000ull, 0x3e03e0000ull, 0x1f07e0000ull, 0xfffc0000,
        0x7ff80000, 0x1ff80000, 0x1e00000, 0x1e00000, 0x1e00000, 0x1e00000, 0x1e00000, 0x1e0e00000ull,
        0x7fce00000ull, 0xfffe00000ull, 0x1fffe00000ull, 0x1e07e00000ull, 0x3c01e00000ull, 0x3c00f00000ull, 0x3c00700000ull, 0x1c00780000ull,
        0x1e00380000ull, 0x1e003c0000ull, 0xf001c0000ull, 0x7801e0000ull, 0x3c03e0000ull, 0x1f07e0000ull, 0xfffc0000, 0x7ffc0000,
        0x1ff80000, 0x3e00000, 0x1e00000, 0x1e00000, 0x1e00000, 0x1e00000, 0x1c0e00000ull, 0x7fee00000ull,
        0xfffe00000ull, 0x1fffe00000ull, 0x1c07e00000ull, 0x3c01f00000ull, 0x3c00f80000ull, 0x3c00780000ull, 0x1e003c0000ull, 0x1f001c0000ull,
        0xf801e0000ull, 0x7c01e0000ull, 0x3e00e0000ull, 0x1f81e0000ull, 0xffe3c0000ull, 0x1ffffc0000ull, 0x1ffff80000ull, 0x3c1fff0000ull,
        0x3c00ffe000ull, 0x1c001ffe00ull, 0x1e0003ffc0ull, 0x1e00007ff8ull, 0xf00000fffull, 0xf000000ffull, 0x78000001full, 0x380000000ull,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    },
    {
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0xfffc0000, 0x7ffff8000ull, 0xfffffe000ull, 0x1f800ffc00ull, 0x1e0000fe00ull,
        0x1c00003f80ull, 0x1c00000fc0ull, 0x1c000003e0ull, 0x1c000001f0ull, 0x1c00000078ull, 0x1e0000003cull, 0xe001c001eull, 0xf001c001eull,
        0x7801c000full, 0x3c01c0007ull, 0x3e01c0007ull, 0x1f01c0003ull, 0xffc1c0003ull, 0x1fff1c0003ull, 0x3fffdc0003ull, 0x3c7ffc0003ull,
        0x1c07fc0007ull, 0x1e00fc000full, 0xf001c00ffull, 0xf000003feull, 0x7800003fcull, 0x3c0000180ull, 0x1e0000000ull, 0x1f0000000ull,
        0xf0000000, 0x78000000, 0x7fe000000ull, 0x1ffff00000ull, 0x1fffff0000ull, 0x3c07fff000ull, 0x3c03fffe00ull, 0x3c01f9ffc0ull,
        0x1c007c1ff0ull, 0x1e003f03f8ull, 0x1e001f80fcull, 0xf0007e03eull, 0xf0003f80full, 0x78000ff07ull, 0x3c0003fffull, 0x1e0000fffull,
        0x3f00003ffull, 0xfff000000ull, 0x1fff800000ull, 0x1e3fe00000ull, 0x3c03f00000ull, 0x3c00f00000ull, 0x3c00780000ull, 0x1e003c0000ull,
        0x1f003c0000ull, 0xf801e0000ull, 0x7c01e0000ull, 0x3f00e0000ull, 0x7fc1e0000ull, 0x1fff3c0000ull, 0x1ffff80000ull, 0x3c3ffc0000ull,
        0x3c03fc0000ull, 0x1c007c0000ull, 0x1e00080000ull, 0xe00000000ull, 0xf00000000ull, 0x780000000ull, 0x7c0000000ull, 0x3e0000000ull,
        0x1f0000000ull, 0xef8000000ull, 0xe7c000000ull, 0xe3e000000ull, 0x1e1f000000ull, 0x1c0fc00000ull, 0x1c07f00000ull, 0x1c01f80000ull,
        0x1c007e0000ull, 0x1c01ff8000ull, 0x1f07ff8000ull, 0x1f9fff0000ull, 0xfff000000ull, 0xffe000000ull, 0xef8000000ull, 0xf00000000ull,
        0x700000000ull, 0x780000000ull, 0x3c0000000ull, 0x1e0000000ull, 0x1f0000000ull, 0xef8000000ull, 0xe7c000000ull, 0xe3e000000ull,
        0x1e1f800000ull, 0x1c0fc00000ull, 0x1c03f00000ull, 0x1c01fc0000ull, 0x1c007f0000ull, 0x1e03ff8000ull, 0x1f07ff8000ull, 0x1fdfff0000ull,
        0xfff000000ull, 0xffc000000ull, 0xf70000000ull, 0xf00000000ull, 0x700000000ull, 0x700000000ull, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    },
  };
  // Il vetro rotto: quante schegge tintinnano, ogni 512 campioni (probabilita' a campione, x 2^16)
  static constexpr uint16_t kShards[57] = {
        2332, 2316, 828, 243, 232, 224, 224, 238, 275, 345, 451, 585,
        723, 830, 874, 839, 733, 585, 432, 302, 206, 144, 109, 89,
        79, 72, 67, 64, 60, 57, 54, 51, 48, 45, 43, 41,
        38, 36, 34, 32, 31, 29, 27, 26, 25, 23, 22, 21,
        20, 19, 18, 17, 16, 15, 14, 13, 13,
  };
  static constexpr const char *kBeater[4] = {"FELT", "RUBBER", "WOOD", "STEEL"};

  // ---- Conti

  // 2^x, x in Q24 e minore di 32; sotto lo zero viene 0
  static uint32_t Exp2(int x) {
    if (x < 0) return 0;
    static constexpr uint32_t kPart[8] = {0x80000000u, 0x55555555u, 0x40000000u, 0x33333333u,
                                          0x2AAAAAABu, 0x24924925u, 0x20000000u, 0x1C71C71Cu};
    const uint32_t y = uint64_t(uint32_t(x) << 8) * 2977044472u >> 32; // la parte dopo la virgola, per ln 2
    uint32_t v = 0x80000000u;
    for (int i = 7; i >= 0; --i) v = 0x80000000u + uint32_t(uint64_t(v) * (uint64_t(y) * kPart[i] >> 32) >> 32);
    v = 0x80000000u + uint32_t(uint64_t(v) * y >> 32);
    return v >> (31 - (x >> 24));
  }
  // log2 di un intero, in Q24
  static int Log2(uint32_t v) {
    if (!v) return -(64 << 24);
    const int zeros = __builtin_clz(v);
    v <<= zeros;
    int r = 31 - zeros;
    for (int i = 0; i < 24; ++i) {
      const uint64_t s = uint64_t(v) * v;
      const bool big = s >> 63;
      v = s >> (big ? 32 : 31);
      r = r * 2 + big;
    }
    return r;
  }
  // Seno e coseno in Q30, un giro intero = 2^32
  static void Turn(uint32_t w, int &c, int &s) {
    const uint32_t k = (w + 0x20000000u) >> 30;
    const int x = int64_t(int32_t(w - (k << 30))) * 1686629713 >> 30;
    const int z = int64_t(x) * x >> 30;
    int p = ONE30 - z / 72, q = ONE30 - z / 90;
    p = ONE30 - int(int64_t(z / 42) * p >> 30);
    p = ONE30 - int(int64_t(z / 20) * p >> 30);
    p = ONE30 - int(int64_t(z / 6) * p >> 30);
    q = ONE30 - int(int64_t(z / 56) * q >> 30);
    q = ONE30 - int(int64_t(z / 30) * q >> 30);
    q = ONE30 - int(int64_t(z / 12) * q >> 30);
    q = ONE30 - int(int64_t(z / 2) * q >> 30);
    p = int64_t(x) * p >> 30;
    c = k == 0 ? q : k == 1 ? -p : k == 2 ? -q : p;
    s = k == 0 ? p : k == 1 ? q : k == 2 ? -p : -q;
  }
  static int Sine(uint32_t w) {
    int c, s;
    Turn(w, c, s);
    return s;
  }
  // Da 0 a 2^31
  uint32_t Random() {
    const uint64_t p = uint64_t(seed) * 16807;
    seed = uint32_t(p & 0x7fffffff) + uint32_t(p >> 31);
    if (seed >= 0x7fffffffu) seed -= 0x7fffffffu;
    return seed;
  }
  // Quanto si muove il modo n nel punto x, da -1 a 1 in Q15; risultato x 2^14
  static int Shape(int f, int n, int x) {
    const int u = min(abs(x), FULL - 1), i = u >> 9;
    const int y = kShape[f][n][i] + ((kShape[f][n][i + 1] - kShape[f][n][i]) * (u & 511) >> 9);
    return x < 0 && (kOdd[f] >> n & 1) ? -y : y;
  }
  // La campana e' curva: un pixel = 256
  static int Arch(int f, int u) { return f == 2 ? ((u * (u / 2) >> 14) * 2816 >> 15) - 1280 : 0; }
  // Quanto e' grande la vibrazione di un modo: 2^27 = 1
  int Size(int n) const {
    const int x = abs(X[n]), y = abs(Y[n]), big = max(x, y), small = min(x, y);
    return max(big, big - big / 8 + small / 2);
  }
  // Da 2^27 = 1 a volt: i picchi si arrotondano, e non passano mai i 3 V
  static int Soften(int64_t v) {
    const int y = constrain(v, -int64_t(ONE30), int64_t(ONE30)) >> 11, m = abs(y); // Q16
    int out = m;
    if (m > 39322) out = 64226 - 620209216 / (m - 14418);
    out = (out * 1152 + 8192) >> 14;
    return y < 0 ? -out : out;
  }

  // ---- Il colpo

  // Il colpo usa i valori di questo momento
  void Take() {
    material = chosen;
    if (form != value[FORMA]) {
      form = value[FORMA];
      for (int n = 0; n < MODES; ++n) {
        X[n] /= 5;
        Y[n] /= 5;
      }
    }
    next_beat = value[BATTENTE];
    const int at = spot * 24 / 25 + int((int64_t(Random()) - ONE30) * 328 >> 30); // mai due colpi uguali
    struck = constrain(at, 0, FULL);
    // Quanto resta appoggiato: meno sulle note alte e se il colpo e' forte
    const int soft_hit = max(force, -72509921);
    // Forza: 50 e' il colpo naturale. Piano resta appoggiato di piu', forte di meno
    const int strong = value[FORZA] * 2 - 100;
    strength = strong * (strong < 0 ? 389555 : 98140);
    touch = -strong * (strong < 0 ? 249213 : 190841);
    touch += kTouch[next_beat][material] - int(int64_t(pitch + 104745983) * 3 / 4) - soft_hit / 5;
    energy = 0;
  }
  // Un modo: quanto si accende colpendo li', e quanto lo spegne un battente morbido
  void Prepare(int n) {
    Tune(n);
    const int light = int64_t(Shape(form, n, struck)) * kWeight[material == GLASS][n] >> 14; // Q14
    const int x = 2 * (pitch + kRatio[form][n] + touch + 2306926) + (15 << 24);
    const int shade = x >= (30 << 24) ? 0 : (1 << 30) / (FULL + int(Exp2(x)));
    const int seen = int64_t(light * int64_t(shade)) * open[n] >> 24; // Q20
    energy += int64_t(seen) * seen >> 16;
    inject[n] = light;
  }
  void Fire() {
    preparing = -1;
    beat = next_beat;
    int bits = 24;
    while (energy > 0xffff0000u) {
      energy >>= 1;
      --bits;
    }
    const int power = force + strength - ONE - (Log2(uint32_t(energy) + 20133) - (bits << 24)) / 2;
    const int64_t gain = Exp2(power + (16 << 24));
    for (int n = 0; n < MODES; ++n) inject[n] = (int64_t(inject[n]) * open[n] >> 15) * gain >> 6;
    voice = kVoice[beat] ? int64_t(kVoice[beat]) * Exp2(force + strength + (30 << 24)) >> 30 : 0;

    const uint32_t length = max(uint32_t(65536), Exp2(touch + (16 << 24))); // campioni, Q16
    left = length;
    single = length <= 98304;
    height = (uint64_t(1686629713) << 16) / length;
    wave_step = (uint64_t(1) << 47) / length;
    wave = wave_step / 2;
    soft = ONE30 - int((int64_t(beat < 2 ? 644245094 : 268435456) << 16) / length);

    since = 0;
    ClockOut(3);
    // Quanto torna su: dipende dal Rimbalzo e da chi tocca chi
    if (value[RIMBALZO] > 1) {
      const int less = Log2(value[RIMBALZO]) - LOG_100 + kBack[beat][material];
      force += less;
      gap += less;
      const int n = gap > 0 ? (Exp2(gap + (8 << 24)) + 255) >> 8 : 0;
      wait = n > 266 && force > -94688194 ? n : 0;
    }
  }
  // Frequenza e durata di un modo
  void Tune(int n) {
    const uint32_t w = min(Exp2(min(pitch + kRatio[form][n] + (32 << 24), (32 << 24) - 1)), uint32_t(2035773783));
    open[n] = w >= 1958465918u ? 0 : min(FULL, int((1958465918u - w) / 7078));
    int scale = -206264237 + (32 << 24) + int(int64_t(FULL / 2 - decay) * 153845812 >> 15);
    if (material) scale += int(int64_t(pitch + 100702538) * 22938 >> 16);
    const uint32_t loss = kLoss[material] + uint32_t(uint64_t(w) * uint32_t(kDull[material]) >> 32); // Q16
    const int fade = min(uint64_t(loss) * Exp2(scale) >> 24, uint64_t(29 << 24));
    const int stay = Exp2((30 << 24) - fade);
    int c, s;
    Turn(w, c, s);
    turn_x[n] = int64_t(c) * stay >> 30;
    turn_y[n] = int64_t(s) * stay >> 30;
  }

  // ---- Il vetro rotto
  //   Glass con la Forza al massimo va in frantumi. I dieci modi diventano dieci schegge, che
  //   tintinnano a caso finche' sono tutte a terra. Torna intero premendo un encoder.

  void Crash() {
    Sweep();
    material = GLASS;
    form = value[FORMA];
    next_beat = beat = value[BATTENTE];
    struck = spot * 24 / 25;
    left = 0;
    voice = 0;
    wait = 0;
    crack = ONE30 / 4 * 3 / 8;
    broken = 1;
    since = 0;
    scene = true;
    breaks = breaks + 1;
    ClockOut(3);
  }
  void Shards() {
    if (broken <= MODES) Ping(broken - 1, 46976205);
    else if (broken >> 9 < 57 && (Random() >> 15) < kShards[broken >> 9]) Ping(turn, broken < 1167 ? 40265318 : 32212255);
    crack = int64_t(crack) * (crack > 16106127 ? 1065688760 : 1071057470) >> 30;
    if (++broken > 2 * SECOND) Sweep();
  }
  // Una scheggia: una nota acuta a caso, corta, da un punto a caso
  void Ping(int n, int big) {
    const uint32_t w = Exp2(-55253878 + (32 << 24) + int(int64_t(Random()) * 34735369 >> 31));
    const int fade = 328360000 / (1311 + int(int64_t(Random()) * 7209 >> 31));
    const int stay = Exp2((30 << 24) - fade);
    int c, s;
    Turn(w, c, s);
    turn_x[n] = int64_t(c) * stay >> 30;
    turn_y[n] = int64_t(s) * stay >> 30;
    side[n] = 11469 + int(int64_t(Random()) * 42598 >> 31);
    const int64_t r = Random() >> 16;
    X[n] += big / 20 * 3 + int((big / 20 * 17) * (r * r * r >> 15) >> 30);
  }
  void Sweep() {
    broken = 0;
    crack = 0;
    for (int n = 0; n < MODES; ++n) X[n] = Y[n] = 0;
  }
  // Premere un encoder rimette insieme il vetro, da quando compare OOPS. E non fa altro
  bool Mend() {
    if (!scene) return false;
    if (since > SECOND) scene = false;
    return true;
  }

  // Le schegge sullo schermo: ogni punto della parola va col centro piu' vicino. Un pixel = 256
  struct Piece {
    int16_t seed_x, seed_y, from_x, from_y; // pixel; da dove viene, x 16
    int x, y, speed_x, speed_y, angle, spin;
    int16_t size, floor;
  };
  static int Root(int v) {
    int r = 0;
    for (int bit = 1 << 15; bit; bit >>= 1)
      if ((r + bit) * (r + bit) <= v && r + bit < 46340) r += bit;
    return r;
  }
  int Chance(int range) { // da 0 a range - 1, senza toccare il caso del suono
    dice = dice * 1664525 + 1013904223;
    return (dice >> 16) * range >> 16;
  }
  bool Lit(int x, int y) const {
    if (x < 0 || x > 127) return false;
    const int row = y - top[x];
    return row >= 0 && row < 64 && (kWord[GLASS][x] >> row & 1);
  }
  int Far(int k, int x, int y) const { // in sedicesimi di pixel, al quadrato
    const int dx = (x - piece[k].seed_x) * 16, dy = (y - piece[k].seed_y) * 16;
    return dx * dx + dy * dy;
  }
  // Di chi e' il punto, -1 = di nessuno
  int Owner(int x, int y) const {
    int k = 0, best = Far(0, x, y);
    for (int i = 1; i < PIECES; ++i) {
      const int d = Far(i, x, y);
      if (d < best) {
        best = d;
        k = i;
      }
    }
    return Mine(k, x, y) ? k : -1;
  }
  // Il punto e' di questa scheggia? Sul confine no: e' la crepa
  bool Mine(int k, int x, int y) const {
    const int d = Far(k, x, y), edge = d + Root(d) * 29 + 207;
    for (int i = 0; i < PIECES; ++i)
      if (i != k && Far(i, x, y) <= edge) return false;
    return true;
  }
  void Smash() {
    dice += seed;
    for (int x = 0; x < 128; ++x)
      top[x] = 15 + ((Arch(value[FORMA], constrain((x - 64) * 65536 / Width(GLASS), -FULL, FULL)) + 128) >> 8);
    const int hit_x = 64 + (struck * 54 >> 15);
    for (int k = 0; k < PIECES; ++k) {
      piece[k].seed_x = k < 9 ? hit_x - 17 + Chance(34) : 12 + Chance(104);
      piece[k].seed_y = 16 + Chance(36);
    }
    // Una passata per trovare il centro di ogni scheggia, una per la grandezza
    int count[PIECES] = {}, far[PIECES] = {};
    for (int k = 0; k < PIECES; ++k) piece[k].x = piece[k].y = 0;
    for (int pass = 0; pass < 2; ++pass) {
      for (int x = 4; x < 124; ++x)
        for (int y = 8; y < 62; ++y) {
          if (!Lit(x, y)) continue;
          const int k = Owner(x, y);
          if (k < 0) continue;
          Piece &p = piece[k];
          if (pass) {
            const int dx = x * 16 - p.from_x, dy = y * 16 - p.from_y;
            far[k] = max(far[k], dx * dx + dy * dy);
          } else {
            ++count[k];
            p.x += x;
            p.y += y;
          }
        }
      for (int k = 0; k < PIECES && !pass; ++k) {
        if (!count[k]) continue;
        piece[k].from_x = piece[k].x * 16 / count[k];
        piece[k].from_y = piece[k].y * 16 / count[k];
      }
    }
    for (int k = 0; k < PIECES; ++k) {
      Piece &p = piece[k];
      p.size = count[k] < 3 ? 0 : Root(far[k]) / 16 + 2; // le briciole no
      if (!p.size) continue;
      p.x = p.from_x * 16;
      p.y = p.from_y * 16;
      const int dx = p.from_x - hit_x * 16, dy = p.from_y - 18 * 16, d = Root(dx * dx + dy * dy) + 64;
      const int push = 14 * 256 + 600 * 256 * 16 / (d + 128);
      p.speed_x = dx * push / d + (Chance(16) - 8) * 256;
      p.speed_y = dy * push / d / 2 - (22 + Chance(26)) * 256;
      p.angle = 0;
      p.spin = (Chance(1100) - 550) * 104; // 65536 = un giro
      p.floor = (62 - Chance(4) - min(4, p.size / 3)) * 256 - 128;
    }
    moved = since;
  }
  void DrawPieces() {
    const uint32_t now = since;
    const int step = min(now - moved, uint32_t(833));
    moved = now;
    for (int k = 0; k < PIECES; ++k) {
      Piece &p = piece[k];
      if (!p.size) continue;
      if (now > SECOND * 6 / 100) { // prima si crepa, poi vola
        p.speed_y += step * 4608 / 1000;
        p.x += p.speed_x * step / SECOND;
        p.y += p.speed_y * step / SECOND;
        p.angle += p.spin * step / SECOND;
        if (p.y > p.floor) {
          p.y = p.floor;
          p.speed_y = -p.speed_y * 3 / 10;
          p.speed_x /= 2;
          p.spin /= 3;
          if (abs(p.speed_y) < 14 * 256) p.speed_y = p.speed_x = p.spin = 0;
        }
      }
      int c, s;
      Turn(uint32_t(p.angle) << 16, c, s);
      c >>= 16; // Q14
      s >>= 16;
      const int at_x = (p.x + 128) >> 8, at_y = (p.y + 128) >> 8, r = p.size;
      for (int j = max(-r, -at_y); j <= r && at_y + j < 64; ++j)
        for (int i = max(-r, -at_x); i <= r && at_x + i < 128; ++i) {
          const int x = (p.from_x * 1024 + i * c + j * s + 8192) >> 14, y = (p.from_y * 1024 - i * s + j * c + 8192) >> 14;
          if (Lit(x, y) && Mine(k, x, y)) gfxPixel(at_x + i, at_y + j);
        }
    }
    if (now > SECOND) Print("OOPS!", 128, 21);
    if (now > SECOND * 8 / 5) {
      Print("YOU'VE JUST BROKEN", 128, 30);
      Print("YOUR INSTRUMENT...", 128, 37);
    }
  }

  // ---- Lo schermo

  static int Width(int word) { return word == 0 ? 118 : word == 1 ? 120 : word == 2 ? 116 : 108; }

  void DrawText() const {
    static constexpr const char *kName[PARAMETERS] = {"BATTENTE", "NOTA", "DECAY", "PUNTO", "FORMA", "RIMBALZO", "FORZA"};
    static constexpr const char *kNote[12] = {"DO", "DO+", "RE", "RE+", "MI", "FA", "FA+", "SOL", "SOL+", "LA", "LA+", "SI"};
    static constexpr const char *kForm[3] = {"BAR", "PLATE", "BELL"};
    char word[12] = "";
    const int p = parameter, v = value[p];
    if (p == BATTENTE) {
      strcpy(word, kBeater[v]);
    } else if (p == FORMA) {
      strcpy(word, kForm[v]);
    } else if (p == NOTA) {
      strcpy(word, kNote[v % 12]);
      strcat(word, " ");
      WriteNumber(word + strlen(word), v / 12 - 1);
    } else {
      WriteNumber(word, v);
    }
    Print(kName[p], 128, 50);
    const int x = Print(word, 128, 57);
    gfxInvert(x - 1, 56, strlen(word) * 4 + 1, 7);
  }
  static void WriteNumber(char *word, int n) {
    if (n >= 100) *word++ = '0' + n / 100;
    if (n >= 10) *word++ = '0' + n / 10 % 10;
    *word++ = '0' + n % 10;
    *word = 0;
  }
  // Caratteri 3x5, piu' piccoli di quelli del modulo. twice = il centro, per due
  static int Print(const char *s, int twice, int y) {
    static constexpr char kLetters[] = "+-./0123456789ABCDEFGILMNOPRSTUVWYZJK!'";
    static constexpr uint16_t kGlyph[] = {
        0x05D0, 0x01C0, 0x0002, 0x12A4, 0x7B6F, 0x2C97, 0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39AA,
        0x7252, 0x7BEF, 0x7BCE, 0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x7497,
        0x4927, 0x5FED, 0x6B6D, 0x2B6A, 0x6BA4, 0x6BAD, 0x388E, 0x7492, 0x5B6F, 0x5B6A, 0x5BFD, 0x5A92, 0x72A7, 0x126A, 0x5BAD, 0x2482, 0x2400};
    const int size = strlen(s), left = constrain((twice - size * 4 + 2) >> 1, 2, 127 - size * 4);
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

  int body = 0, parameter = BATTENTE;
  int value[PARAMETERS] = {2, 57, 50, 30, 0, 0, 50};
  volatile bool request = false;

  int smooth[4] = {0, 0, 0, 0};
  int pitch = 0, decay = FULL / 2;
  volatile int spot = 0, chosen = 0; // chosen = il corpo, contando CV4

  int preparing = -1; // quale modo del prossimo colpo, -1 = nessun colpo in arrivo
  int material = 0, form = 0, beat = 2, next_beat = 2;
  volatile int struck = 0;
  int strength = 0; // la Forza, logaritmo
  int touch = 0, force = 0, gap = 0, wait = 0; // force e gap sono logaritmi
  uint64_t energy = 0;
  uint32_t seed = 77;

  volatile int X[MODES] = {}, Y[MODES] = {}; // dove sta girando ogni modo, 2^27 = 1
  int turn_x[MODES] = {}, turn_y[MODES] = {}, open[MODES] = {}, inject[MODES] = {};
  int turn = 0, sum = 0, loud = 0;

  int left = 0, height = 0, soft = ONE30; // finche' il battente tocca
  bool single = false;
  uint32_t wave = 0, wave_step = 0;
  int voice = 0, voice_x = 0, voice_y = 0;

  static constexpr int PIECES = 26;
  volatile bool scene = false; // il vetro e' rotto, finche' non lo si rimette insieme
  volatile int breaks = 0;
  int drawn = 0, broken = 0, crack = 0, hiss = 0; // broken = campioni da quando si e' rotto, 0 = finito
  int side[MODES] = {};
  Piece piece[PIECES] = {};
  int8_t top[128] = {}; // da che riga comincia la parola, colonna per colonna
  uint32_t dice = 1, moved = 0;

  volatile uint32_t since = 1 << 20;
  volatile int text_ticks = 0;
};

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr int Colpo::FULL;
constexpr int Colpo::FIVE;
constexpr int16_t Colpo::kShape[3][Colpo::MODES][65];
constexpr uint16_t Colpo::kOdd[3];
constexpr int Colpo::kRatio[3][Colpo::MODES];
constexpr int Colpo::kOther[3][Colpo::MODES];
constexpr int Colpo::kWeight[2][Colpo::MODES];
constexpr uint16_t Colpo::kLess[Colpo::MODES];
constexpr int Colpo::kLoss[4];
constexpr int Colpo::kDull[4];
constexpr int Colpo::kTouch[4][4];
constexpr int Colpo::kBack[4][4];
constexpr int Colpo::kHiss[4];
constexpr int Colpo::kVoice[4];
constexpr int Colpo::kVoiceTurn[4][2];
constexpr uint64_t Colpo::kWord[4][128];
constexpr uint16_t Colpo::kShards[57];
constexpr const char *Colpo::kBeater[4];

Colpo colpo_instance;

void COLPO_init() { colpo_instance.BaseStart(); }
static constexpr size_t COLPO_storageSize() { return sizeof(Colpo::Saved); }
static size_t COLPO_save(void *storage) {
  const Colpo::Saved s = colpo_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t COLPO_restore(const void *storage) {
  Colpo::Saved s;
  memcpy(&s, storage, sizeof(s));
  colpo_instance.Restore(s);
  return sizeof(s);
}
void COLPO_isr() { colpo_instance.BaseController(); }
void COLPO_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) colpo_instance.Resume();
}
void COLPO_loop() {}
void COLPO_menu() { colpo_instance.BaseView(); }
void COLPO_screensaver() { colpo_instance.DrawFigure(); }

void COLPO_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_L) colpo_instance.Hit();
  if (event.control == OC::CONTROL_BUTTON_R) colpo_instance.NextParameter();
}
void COLPO_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) colpo_instance.TurnBody(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) colpo_instance.TurnValue(event.value);
}

#endif // ENABLE_APP_COLPO
