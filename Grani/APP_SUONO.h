// La memoria del suono, una sola per tutte le app che registrano (Grani e Nastro):
// 24 KB, un numero da 8 bit per campione, fitto vicino allo zero (mu-law)
#ifndef ISCO_APP_SUONO_H
#define ISCO_APP_SUONO_H

static constexpr int SUONO_CELLS = 24576;
static int8_t suono_cells[SUONO_CELLS];

struct Suono {
  // Chi apre l'app si prende la memoria. Vero se prima la usava un'altra
  static bool Take(char who) {
    static char owner = 0;
    const bool changed = owner != who;
    owner = who;
    return changed;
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
  // 2 alla i/64, x 32768
  static constexpr uint32_t kPower[65] = {
      32768, 33125, 33486, 33850, 34219, 34591, 34968, 35349, 35734, 36123, 36516, 36914, 37316,
      37722, 38133, 38548, 38968, 39392, 39821, 40255, 40693, 41136, 41584, 42037, 42495, 42958,
      43425, 43898, 44376, 44859, 45348, 45842, 46341, 46846, 47356, 47871, 48393, 48920, 49452,
      49991, 50535, 51085, 51642, 52204, 52773, 53347, 53928, 54515, 55109, 55709, 56316, 56929,
      57549, 58176, 58809, 59449, 60097, 60751, 61413, 62081, 62757, 63441, 64132, 64830, 65536,
  };
};

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr uint16_t Suono::kDecode[];
constexpr uint16_t Suono::kSteps[];
constexpr uint32_t Suono::kPower[];

#endif // ISCO_APP_SUONO_H
