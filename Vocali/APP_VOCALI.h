// Vocali: una voce che canta vocali, app a tutto schermo per O_C Phazerville (T32)
//
//   La bocca e' un tubo di diciassette pezzi che cambia forma con la vocale. Dentro ci soffiano le
//   corde vocali (uomo, donna) oppure tre denti di sega (robot, come un vocoder). La vocale riempie lo
//   schermo: stampatello per l'uomo, corsivo per la donna, codice binario per il robot. Zitta e' un
//   filo fermo; quando suona si riempie, e trema con l'onda vera della voce.
//   Vowels  = i e E ae a O o u y, in cerchio, con tutte le vie di mezzo
//   Pitch   = la nota                  Breath = la forza del fiato
//   Pressed = da soffiata a stretta    Vibrato, Glide = quanto trema e quanto scivola la nota
//   Voice   = man, woman, robot         Decay = in quanto si spegne dopo un trigger, in ms
//   CV1 = Pitch (1 V/oct)   CV2 = Vowels (una ogni mezzo volt)   CV3 = Breath   CV4 = Pressed (6 V = tutto)
//   Tasto su = voce continua: TR1 non conta   Tasto giu' = la voce aspetta TR1: a ogni trigger attacca e
//   si spegne con Decay (un gate lungo la tiene su finche' e' alto)
//   TR2 = una vocale a caso
//   A = voce   B = la seconda voce, per il coro: una quinta sopra. Se canta l'uomo risponde la
//   donna, e viceversa; il robot ha un secondo robot   C = inviluppo, da 0 a 5 V
//   D = un trigger a ogni vocale nuova
//   Encoder sinistro = Vowels        (premi: voce si' o no, quando e' continua)
//   Encoder destro   = il parametro  (premi: passa al prossimo)
//
// Anatomia, misure delle vocali e idea vengono da CHIMERA, Copyright (c) 2026 Jameson Hodge, licenza MIT
// (il testo e' in LICENZA-CHIMERA.txt): github.com/jamesondh/chimera-vocal-synth
//
// Per attivarla: -DENABLE_APP_VOCALI in platformio.ini e in OC_apps.cpp
//   #include "APP_VOCALI.h"
//   DECLARE_APP('V','O', "Vocali", VOCALI),

#ifdef ENABLE_APP_VOCALI

#include "HSApplication.h"

#ifndef FASTRUN // sul Mac non serve
#define FASTRUN
#endif

// Conti in numeri interi: il Teensy 3.2 non ha la virgola mobile. I suoni sono in Q20 (1 << 20 = 1),
// i logaritmi in Q24 (1 << 24 = il doppio), sullo schermo un pixel = 256.
class Vocali : public HSApplication {
public:
  static constexpr int VOWELS = 9;
  enum { PITCH, BREATH, PRESSED, VIBRATO, GLIDE, VOICE, DECAY, PARAMETERS };
  enum { MAN, WOMAN, ROBOT };
  struct Saved {
    uint8_t vowel, parameter, pitch, breath, pressed, vibrato, glide_low, glide_high, voice, decay;
  };

  void Start() {}
  void Resume() {}

  void Controller() {
    if (text_ticks > 0) --text_ticks;
    ++ticks;
    smooth[0] += (In(0) * 256 - smooth[0]) >> 2;
    if (const int i = count & 3) smooth[i] += (In(i) * 256 - smooth[i]) >> 4;
    Trigger();
    if (Clock(1)) { // una vocale a caso, mai la stessa di prima
      const uint32_t z = one.Random() ^ ticks * 2654435761u;
      vowel = ((vowel + 2) / 4 + 1 + (z >> 28) / 2) % VOWELS * 4;
    }
    who = value[VOICE];
    one.who = who;
    two.who = who == ROBOT ? ROBOT : who == MAN ? WOMAN : MAN;

    // I conti lenti, un po' per campione e mai tutti insieme
    switch (count & 15) {
      case 0: Pitch(one); break;
      case 4: Pitch(two); break;
      case 8: Breath(one); break;
      case 12: Breath(two); break;
    }
    if (count & 1) {
      Mouth(two, slot < 10 ? slot + 10 : slot - 10);
      if (++slot == 20) slot = 0;
    } else {
      if (slot == PIECES) Vowel();
      Mouth(one, slot);
    }
    ++count;
    const int a = one.Sing(one.amp > ONE / 3), b = two.Sing(two.amp > ONE / 3);

    const int bin = uint64_t(one.phase) * BINS >> 32;
    scope[bin] += (constrain(a >> 5, -32767, 32767) - scope[bin]) * 23 >> 6;

    Out(0, Soften(a));
    Out(1, Soften(b));
    Out(2, min(FIVE, int(int64_t(one.loud) * (FIVE * 5) >> 26)));
  }

  void View() {
    Animate();
    Draw();
    if (text_ticks > 0) DrawText();
  }
  void DrawFigure() {
    Animate();
    Draw();
  }

  void TurnVowel(int direction) {
    vowel = ((vowel + direction) % (VOWELS * 4) + VOWELS * 4) % (VOWELS * 4);
    naming = true;
    choosing = false;
    text_ticks = TEXT_TIME;
  }
  void TurnValue(int direction) {
    const int p = parameter;
    int v = value[p];
    if (p == GLIDE || p == DECAY) {
      for (; direction > 0; --direction) v = min((v * 5 + 2) / 4, Highest(p));
      for (; direction < 0; ++direction) v = max((v * 8 + 5) / 10, Lowest(p));
    } else {
      v += p == PITCH ? direction : p == BREATH ? direction * 4 : p == VOICE ? (direction > 0 ? 1 : -1) : direction * 5;
    }
    value[p] = constrain(v, Lowest(p), Highest(p));
    naming = choosing = false;
    text_ticks = TEXT_TIME;
  }
  void NextParameter() {
    parameter = (parameter + 1) % PARAMETERS;
    naming = choosing = false;
    text_ticks = TEXT_TIME;
  }
  // Zitta o no, quando e' continua
  void Press() {
    wanted = !wanted;
    text_ticks = 0;
  }
  // Su = voce continua, giu' = aspetta i trigger
  void Wait(bool yes) {
    waiting = yes;
    wanted = true;
    naming = false;
    choosing = true;
    text_ticks = TEXT_TIME;
  }

  static int Lowest(int p) { return p == PITCH ? 28 : p == BREATH ? 20 : p == GLIDE ? 5 : p == DECAY ? 2 : 0; }
  static int Highest(int p) { return p == PITCH ? 84 : p == BREATH ? 220 : p == PRESSED ? 100 : p == VIBRATO ? 120 : p == GLIDE ? 600 : p == DECAY ? 250 : 2; }
  Saved Save() const {
    Saved s;
    s.vowel = vowel;
    s.parameter = parameter;
    s.pitch = value[PITCH];
    s.breath = value[BREATH];
    s.pressed = value[PRESSED];
    s.vibrato = value[VIBRATO];
    s.glide_low = value[GLIDE] & 255;
    s.glide_high = value[GLIDE] >> 8;
    s.voice = value[VOICE] + waiting * 16;
    s.decay = value[DECAY];
    return s;
  }
  void Restore(const Saved &s) {
    waiting = s.voice >> 4 & 1;
    vowel = min(int(s.vowel), VOWELS * 4 - 1);
    parameter = min(int(s.parameter), PARAMETERS - 1);
    const int v[PARAMETERS] = {s.pitch, s.breath, s.pressed, s.vibrato, s.glide_low + s.glide_high * 256, s.voice & 15, s.decay ? s.decay : 25};
    for (int i = 0; i < PARAMETERS; ++i) value[i] = constrain(v[i], Lowest(i), Highest(i));
  }

private:
  static constexpr int ONE = 1 << 24;
  static constexpr int ONE30 = 1 << 30;
  static constexpr int UNIT = 65536; // 1 in Q16
  static constexpr int SECOND = 16667;
  static constexpr int TEXT_TIME = SECOND * 5 / 2;
  static constexpr int HOLD = SECOND / 25;
  static constexpr int FIVE = 7680; // 5 V
  static constexpr int BINS = 48, PIECES = 18;
  static constexpr int RING = VOWELS * 1024; // il giro delle vocali: 1024 = una vocale
  // Logaritmi, in Q24
  static constexpr int LOG_STEP = 448902145; // un la a 440 Hz: quanto avanza la fase, 2^32 = un giro
  static constexpr int LOG_LOW = 379486355;  // 25 Hz
  static constexpr int LOG_HIGH = 478587534; // 1500 Hz
  static constexpr int LOG_MEAN = 368110680; // la forza giusta, 0,06 in Q26
  static constexpr int LOG_MOST = 23127587;  // alzare il volume, al massimo 2,6 volte

  // La bocca: quanto e' largo ogni pezzo del tubo (4096 = 1 cm2), un quarto di vocale alla volta.
  // Prima l'uomo e il robot, poi la donna, che ha la gola piu' corta
  static constexpr uint16_t kArea[2][VOWELS * 4][PIECES] = {
    {
      {4876, 5331, 12725, 15452, 30052, 31591, 30003, 31794, 11302, 4316, 2356, 2260, 2697, 3562, 5700, 5700, 5700, 5700},
      {4876, 5331, 12644, 15032, 28835, 30838, 29037, 32309, 12767, 5597, 3543, 3540, 3906, 5014, 6536, 6536, 6536, 6536},
      {4876, 5331, 12563, 14606, 27656, 30119, 28140, 32799, 14367, 7278, 4899, 4972, 5442, 6363, 7248, 7248, 7248, 7248},
      {4876, 5331, 12482, 14174, 26515, 29435, 27505, 33091, 15881, 8684, 6591, 6537, 6928, 7567, 8019, 8019, 8019, 8019},
      {4876, 5331, 12400, 13811, 25407, 28794, 26955, 32921, 17658, 10091, 8164, 8211, 8503, 8884, 8830, 8830, 8830, 8830},
      {4876, 5331, 12331, 13542, 24384, 27532, 26173, 32782, 19004, 11693, 10289, 10713, 10950, 10985, 10211, 10211, 10211, 10211},
      {4876, 5331, 12261, 13271, 23296, 26202, 25563, 32811, 20281, 13365, 12599, 13397, 13540, 13133, 11428, 11428, 11428, 11428},
      {4876, 5331, 12189, 12996, 22236, 24919, 25128, 33045, 21749, 15306, 15170, 16239, 16251, 15255, 12880, 12880, 12880, 12880},
      {4876, 5331, 12117, 12717, 21209, 23894, 24885, 33481, 23392, 17351, 17891, 19222, 19060, 17316, 14209, 14209, 14209, 14209},
      {4876, 5331, 12067, 12511, 20718, 23540, 25254, 34519, 24941, 19348, 20284, 21718, 20897, 17960, 17960, 17960, 17960, 17960},
      {4876, 5331, 12016, 12303, 20139, 23191, 25779, 35714, 26513, 21446, 22772, 24235, 22899, 18283, 18283, 18283, 18283, 18283},
      {4876, 5331, 11964, 12092, 19568, 22944, 26457, 37118, 28231, 23650, 25369, 26763, 24895, 18951, 18951, 18951, 18951, 18951},
      {4876, 5331, 11911, 11878, 19033, 22895, 27273, 38612, 30096, 25948, 28055, 29334, 26798, 20200, 20200, 20200, 20200, 20200},
      {4876, 5331, 11793, 11348, 16718, 19569, 24713, 36803, 28618, 25841, 29469, 32397, 30849, 21793, 21793, 21793, 21793, 21793},
      {4876, 5331, 11672, 10817, 14235, 16417, 22373, 35236, 27868, 26180, 31468, 36066, 35485, 25418, 25418, 25418, 25418, 25418},
      {4876, 5331, 11549, 10291, 11740, 13568, 20126, 33787, 27726, 26933, 33938, 40271, 40648, 28558, 28558, 28558, 28558, 28558},
      {4876, 5331, 11423, 9966, 9472, 10927, 17978, 32684, 28122, 28259, 37101, 45173, 45882, 30250, 30250, 30250, 30250, 30250},
      {4876, 5331, 11364, 9644, 8018, 8383, 14005, 27310, 25869, 24707, 34133, 44249, 47135, 32835, 32835, 32835, 32835, 32835},
      {4876, 5331, 11307, 9419, 6780, 6243, 10488, 22306, 23655, 21219, 30869, 43013, 47642, 35456, 21661, 21661, 21661, 21661},
      {4876, 5331, 11250, 9258, 5732, 4386, 7417, 17480, 21096, 18108, 27358, 40994, 47538, 38644, 21551, 21551, 21551, 21551},
      {4876, 5331, 11194, 9102, 4834, 2837, 4535, 12946, 18567, 15087, 23923, 38294, 46919, 41713, 21804, 21804, 21804, 21804},
      {4876, 5331, 11299, 9563, 5468, 2983, 4235, 11408, 16649, 12735, 20480, 34318, 43794, 41143, 21647, 21647, 21647, 21647},
      {4876, 5331, 11402, 10019, 6170, 3154, 3955, 10035, 15070, 10670, 17261, 30436, 40607, 39733, 21634, 21634, 21634, 21634},
      {4876, 5331, 11501, 10471, 6998, 3421, 3720, 8820, 13612, 8759, 14269, 26727, 37288, 37589, 21588, 9568, 9568, 9568},
      {4876, 5331, 11597, 10918, 7942, 3847, 3538, 7820, 12278, 7051, 11461, 23099, 33979, 35321, 21943, 9126, 9126, 9126},
      {4876, 5331, 11719, 11368, 10232, 6245, 5253, 9222, 10864, 4803, 8346, 17864, 28201, 30419, 20021, 8804, 8804, 8804},
      {4876, 5331, 11837, 11815, 12602, 9081, 7195, 10890, 9792, 3471, 5721, 13119, 22617, 25609, 18348, 8067, 8067, 8067},
      {4876, 5331, 11954, 12258, 14959, 12297, 9582, 12612, 9020, 2440, 3662, 9014, 17317, 20892, 16386, 7114, 7114, 7114},
      {4876, 5331, 12068, 12697, 17318, 15788, 12281, 14611, 8708, 1564, 2083, 5517, 12358, 16284, 13939, 6110, 3873, 3873},
      {4876, 5331, 12056, 12724, 18245, 19337, 15736, 17795, 10974, 2061, 1807, 3869, 8855, 13162, 12563, 6327, 4534, 4534},
      {4876, 5331, 12044, 12749, 18809, 22741, 19452, 21244, 13810, 2764, 1662, 2676, 5982, 9848, 10624, 6312, 5167, 5167},
      {4876, 5331, 12031, 12773, 19105, 25897, 23479, 24938, 17243, 3719, 1606, 1787, 3594, 6395, 8300, 6034, 5771, 5771},
      {4876, 5331, 12019, 12795, 19190, 28638, 27517, 29122, 20902, 4737, 1628, 1157, 1868, 3119, 5342, 5462, 6318, 6318},
      {4876, 5331, 12190, 13285, 21939, 29798, 27927, 30583, 17638, 4387, 1748, 1425, 2189, 3288, 5741, 5957, 5957, 5957},
      {4876, 5331, 12365, 13794, 24778, 30647, 28368, 31828, 14967, 4365, 1918, 1746, 2390, 3400, 5450, 7297, 7297, 7297},
      {4876, 5331, 12544, 14488, 27554, 31273, 28908, 32656, 12775, 4164, 2118, 2020, 2570, 3507, 5437, 5437, 5437, 5437},
    },
    {
      {4496, 6782, 14562, 21431, 32500, 29913, 29969, 8993, 3149, 2210, 2550, 3378, 5746, 5746, 5746, 5746, 5746, 5746},
      {4496, 6779, 14393, 20531, 31686, 28981, 30793, 10358, 4368, 3450, 3803, 4741, 6673, 6673, 6673, 6673, 6673, 6673},
      {4496, 6775, 14225, 19640, 30921, 28166, 31471, 11817, 5974, 4826, 5310, 6167, 7454, 7454, 7454, 7454, 7454, 7454},
      {4496, 6772, 14056, 18758, 30193, 27544, 32020, 13280, 7579, 6431, 6841, 7430, 8267, 8267, 8267, 8267, 8267, 8267},
      {4496, 6769, 13888, 17884, 29516, 26975, 32250, 14849, 9093, 8058, 8470, 8796, 9087, 9087, 9087, 9087, 9087, 9087},
      {4496, 6766, 13728, 17235, 28261, 26146, 32337, 16206, 10928, 10428, 10966, 10961, 10430, 10430, 10430, 10430, 10430, 10430},
      {4496, 6764, 13567, 16571, 26904, 25446, 32481, 17603, 12840, 13000, 13623, 13179, 13179, 13179, 13179, 13179, 13179, 13179},
      {4496, 6762, 13403, 15961, 25591, 24911, 32841, 19154, 15059, 15767, 16410, 15409, 15409, 15409, 15409, 15409, 15409, 15409},
      {4496, 6760, 13237, 15425, 24471, 24590, 33428, 20819, 17416, 18677, 19318, 17606, 17606, 17606, 17606, 17606, 17606, 17606},
      {4496, 6758, 13116, 15098, 24040, 24871, 34472, 22499, 19556, 21193, 21357, 18555, 18555, 18555, 18555, 18555, 18555, 18555},
      {4496, 6757, 12994, 14745, 23555, 25295, 35653, 24226, 21809, 23776, 23533, 19149, 19149, 19149, 19149, 19149, 19149, 19149},
      {4496, 6756, 12870, 14391, 23136, 25878, 37092, 26058, 24189, 26418, 25685, 19886, 19886, 19886, 19886, 19886, 19886, 19886},
      {4496, 6754, 12744, 14040, 22902, 26594, 38623, 28008, 26672, 29090, 27809, 21001, 21001, 21001, 21001, 21001, 21001, 21001},
      {4496, 6752, 12441, 12976, 19355, 23943, 36684, 26886, 27099, 31425, 31657, 23130, 23130, 23130, 23130, 23130, 23130, 23130},
      {4496, 6750, 12134, 11814, 15992, 21513, 35137, 26362, 28029, 34362, 36085, 26823, 26823, 26823, 26823, 26823, 26823, 26823},
      {4496, 6747, 11823, 10549, 12946, 19170, 33791, 26381, 29391, 37801, 41049, 30104, 30104, 30104, 30104, 30104, 30104, 30104},
      {4496, 6745, 11508, 9445, 10188, 16940, 32780, 26949, 31347, 41951, 46425, 32465, 32465, 32465, 32465, 32465, 32465, 32465},
      {4496, 6743, 11393, 8525, 7943, 13112, 27535, 24304, 27848, 39939, 47260, 34940, 34940, 34940, 34940, 34940, 34940, 34940},
      {4496, 6740, 11280, 7772, 6074, 9750, 22518, 22013, 24216, 37511, 47506, 37463, 37463, 37463, 37463, 37463, 37463, 37463},
      {4496, 6738, 11169, 7195, 4432, 6830, 17947, 19534, 20626, 34631, 46789, 40747, 21074, 21074, 21074, 21074, 21074, 21074},
      {4496, 6735, 11061, 6710, 3039, 4169, 13394, 17190, 17133, 31447, 45447, 43114, 21395, 21395, 21395, 21395, 21395, 21395},
      {4496, 6737, 11333, 7344, 3313, 3921, 11823, 15214, 14326, 27530, 41955, 42314, 21228, 21228, 21228, 21228, 21228, 21228},
      {4496, 6738, 11598, 8003, 3637, 3691, 10381, 13556, 11844, 23818, 38553, 40318, 21140, 21140, 21140, 21140, 21140, 21140},
      {4496, 6740, 11858, 8714, 4047, 3525, 9166, 12006, 9659, 20365, 35009, 37943, 21069, 21069, 21069, 21069, 21069, 21069},
      {4496, 6741, 12113, 9454, 4654, 3407, 8199, 10560, 7641, 17069, 31457, 35550, 21071, 21071, 21071, 21071, 21071, 21071},
      {4496, 6745, 12388, 10726, 7321, 5207, 9542, 8737, 5130, 12757, 25654, 30536, 19270, 6957, 6957, 6957, 6957, 6957},
      {4496, 6748, 12658, 11992, 10306, 7259, 11094, 7361, 3613, 9012, 20023, 25623, 17304, 6836, 6836, 6836, 6836, 6836},
      {4496, 6752, 12925, 13194, 13603, 9731, 12729, 6237, 2414, 5870, 14824, 20762, 15434, 6294, 6294, 6294, 6294, 6294},
      {4496, 6755, 13188, 14329, 17100, 12531, 14647, 5362, 1470, 3451, 10124, 16026, 13275, 5565, 5565, 5565, 5565, 5565},
      {4496, 6754, 13187, 14540, 20382, 16028, 17830, 6971, 1695, 2570, 7126, 12746, 12166, 5828, 5828, 5828, 5828, 5828},
      {4496, 6752, 13186, 14652, 23395, 19774, 21290, 8936, 2020, 1971, 4750, 9389, 10469, 5942, 5942, 5942, 5942, 5942},
      {4496, 6751, 13184, 14695, 26085, 23785, 24995, 11778, 2456, 1531, 2873, 5989, 8235, 5904, 5904, 5904, 5904, 5904},
      {4496, 6749, 13182, 14686, 28130, 27739, 29229, 14840, 2941, 1218, 1545, 2936, 5317, 5567, 5567, 5567, 5567, 5567},
      {4496, 6757, 13512, 15999, 29760, 28166, 30593, 12308, 2903, 1421, 1893, 3104, 5664, 6440, 6440, 6440, 6440, 6440},
      {4496, 6766, 13851, 17316, 30930, 28595, 31361, 10886, 2980, 1673, 2180, 3219, 5389, 5389, 5389, 5389, 5389, 5389},
      {4496, 6774, 14201, 19363, 31872, 29057, 31307, 9568, 3026, 1937, 2379, 3342, 5505, 5505, 5505, 5505, 5505, 5505},
    },
  };
  // Quanto e' lungo il tubo, in pezzi: 1024 = uno
  static constexpr uint16_t kLength[2][VOWELS * 4] = {
    {
        16175, 16186, 16200, 16203, 16206, 16147, 16072, 15997, 15924, 15858, 15786, 15717,
        15646, 15600, 15567, 15539, 15498, 15746, 15994, 16257, 16521, 16695, 16867, 17036,
        17205, 17389, 17585, 17785, 17989, 18040, 18087, 18141, 18179, 17666, 17160, 16660,
    },
    {
        13910, 13920, 13932, 13935, 13937, 13886, 13822, 13757, 13695, 13638, 13576, 13517,
        13456, 13416, 13388, 13364, 13328, 13541, 13755, 13981, 14208, 14358, 14505, 14651,
        14796, 14955, 15123, 15295, 15470, 15515, 15555, 15601, 15634, 15193, 14757, 14328,
    },
  };
  // Le lettere: x in pixel dal centro, y da 0 (cima) a 100 (fondo)
  static constexpr int8_t kPoint[][2] = {
    {-22, 0}, {22, 0}, {0, 0}, {0, 100}, {-22, 100}, {22, 100}, {34, 0}, {-32, 0}, {-32, 100}, {34, 100},
    {-32, 50}, {24, 50}, {34, 16}, {14, 0}, {-14, 0}, {-30, 14}, {-26, 40}, {0, 49}, {0, 49}, {-30, 60},
    {-35, 84}, {-16, 100}, {14, 100}, {36, 84}, {-52, 100}, {-6, 0}, {52, 0}, {4, 0}, {4, 100}, {52, 100},
    {4, 50}, {42, 50}, {-36, 68}, {4, 68}, {-38, 100}, {-3, 0}, {3, 0}, {38, 100}, {-26, 68}, {26, 68},
    {-36, 17}, {-16, 0}, {14, 0}, {35, 25}, {35, 75}, {14, 100}, {-16, 100}, {-36, 83}, {0, 0}, {-22, 3},
    {-37, 30}, {-37, 70}, {-22, 97}, {0, 100}, {22, 97}, {37, 70}, {37, 30}, {22, 3}, {0, 0}, {-34, 0},
    {-34, 62}, {-34, 62}, {-22, 94}, {0, 100}, {22, 94}, {34, 62}, {34, 62}, {34, 0}, {-36, 0}, {0, 50},
    {36, 0}, {0, 50}, {0, 100}, {-64, 98}, {-34, 86}, {-4, 34}, {-7, 72}, {2, 97}, {20, 93}, {44, 68},
    {64, 50}, {-64, 95}, {-28, 76}, {14, 42}, {18, 10}, {0, 1}, {-20, 22}, {-24, 66}, {-6, 97}, {20, 96},
    {44, 72}, {64, 50}, {24, 15}, {4, 0}, {-22, 10}, {-20, 37}, {4, 47}, {-24, 56}, {-30, 82}, {-8, 100},
    {22, 92}, {44, 70}, {64, 48}, {-10, 10}, {-32, 1}, {-54, 30}, {-54, 76}, {-36, 98}, {-16, 74}, {-2, 10},
    {-10, 66}, {-2, 84}, {16, 66}, {40, 36}, {40, 8}, {24, 3}, {11, 28}, {12, 74}, {28, 98}, {46, 90},
    {64, 68}, {16, 14}, {-8, 1}, {-34, 28}, {-34, 76}, {-14, 99}, {8, 74}, {22, 5}, {13, 64}, {20, 95},
    {38, 92}, {64, 58}, {-28, 24}, {-8, 2}, {20, 10}, {30, 50}, {14, 90}, {-12, 100}, {-34, 84}, {8, 2},
    {-18, 10}, {-32, 50}, {-20, 92}, {4, 99}, {26, 74}, {27, 30}, {8, 2}, {0, 16}, {18, 30}, {42, 22},
    {64, 4}, {-64, 66}, {-36, 3}, {-42, 52}, {-34, 92}, {-14, 97}, {8, 68}, {20, 3}, {14, 62}, {21, 95},
    {38, 92}, {64, 58}, {-64, 42}, {-36, 1}, {-40, 30}, {-30, 54}, {-8, 54}, {12, 32}, {22, 1}, {14, 48},
    {2, 86}, {-18, 100}, {-28, 88}, {-10, 70}, {24, 54}, {64, 26},
  };
  // I tratti: primo punto, quanti punti, curvo o dritto. Prima lo stampatello, poi il corsivo, uno per vocale
  static constexpr uint8_t kLine[][3] = {
    {0, 2, 0}, {2, 2, 0}, {4, 2, 0}, {6, 4, 0}, {10, 2, 0}, {12, 6, 1}, {18, 6, 1}, {24, 3, 0}, {27, 3, 0}, {30, 2, 0}, {32, 2, 0}, {34, 4, 0}, {38, 2, 0}, {40, 8, 1}, {48, 11, 1}, {59, 2, 0}, {61, 5, 1}, {66, 2, 0}, {68, 3, 0}, {71, 2, 0}, {73, 8, 1}, {81, 11, 1}, {92, 11, 1}, {103, 18, 1}, {121, 11, 1}, {132, 7, 1}, {139, 12, 1}, {151, 11, 1}, {162, 14, 1},
  };
  static constexpr uint8_t kCapital[VOWELS + 1] = {0, 3, 5, 7, 11, 13, 14, 15, 18, 20};
  // Mezza larghezza di un cerchio, dal centro al bordo
  static constexpr uint16_t kRound[65] = {
      256, 256, 256, 256, 255, 255, 255, 254, 254, 253, 253, 252, 251, 251, 250, 249, 248,
      247, 246, 244, 243, 242, 240, 239, 237, 236, 234, 232, 230, 228, 226, 224, 222, 219,
      217, 214, 212, 209, 206, 203, 200, 197, 193, 190, 186, 182, 178, 174, 169, 165, 160,
      155, 149, 143, 137, 131, 124, 116, 108, 99, 89, 77, 63, 45, 0};
  static constexpr int HAND = 20;

  // ---- Conti

  // 2 alla x, con x in Q24
  static uint32_t Exp2(int x) {
    if (x < 0) return 0;
    static constexpr uint32_t kPart[8] = {0x80000000u, 0x55555555u, 0x40000000u, 0x33333333u,
                                          0x2AAAAAABu, 0x24924925u, 0x20000000u, 0x1C71C71Cu};
    const uint32_t y = uint64_t(uint32_t(x) << 8) * 2977044472u >> 32; // la parte dopo la virgola, per ln 2
    uint32_t v = 0x80000000u;
    for (int i = 5; i >= 0; --i) v = 0x80000000u + uint32_t(uint64_t(v) * (uint64_t(y) * kPart[i] >> 32) >> 32);
    v = 0x80000000u + uint32_t(uint64_t(v) * y >> 32);
    return v >> (31 - (x >> 24));
  }
  // log2 di un intero, in Q24 (dodici cifre dopo la virgola)
  static int Log2(uint32_t v) {
    if (!v) return -(64 << 24);
    const int zeros = __builtin_clz(v);
    v <<= zeros;
    int r = 31 - zeros;
    for (int i = 0; i < 12; ++i) {
      const uint64_t s = uint64_t(v) * v;
      const bool big = s >> 63;
      v = s >> (big ? 32 : 31);
      r = r * 2 + big;
    }
    return r * 4096;
  }
  // Gli stessi due, alla buona (un millesimo di ottava) ma sveltissimi: per il volume automatico
  __attribute__((always_inline)) static inline int QuickLog(uint32_t v) {
    const int zeros = __builtin_clz(v), f = v << zeros << 1 >> 16, g = uint32_t(f) * uint32_t(65536 - f) >> 16;
    return ((31 - zeros) << 24) + (f << 8) + (g * (27582 - (f * 5125 >> 15)) >> 8);
  }
  __attribute__((always_inline)) static inline uint32_t QuickExp(int x) {
    const int f = x >> 8 & 0xffff, g = uint32_t(f) * uint32_t(65536 - f) >> 16;
    return uint32_t(65536 + f - (g * (19928 + (f * 2593 >> 15)) >> 16)) << 15 >> (31 - (x >> 24));
  }
  // Seno in Q30, un giro intero = 2^32
  static int Sine(uint32_t w) {
    uint32_t a = w & 0x7fffffffu; // mezzo giro
    if (a > 0x40000000u) a = 0x80000000u - a;
    const int x = int64_t(a) * 1686629713 >> 30; // in radianti, Q30 (al massimo pi/2)
    const int s = int64_t(x) * x >> 31;          // x^2 / 2, Q30
    int p = ONE30 - s / 21;
    p = ONE30 - int(int64_t(s / 10) * p >> 30);
    p = ONE30 - int(int64_t(s / 3) * p >> 30);
    const int y = int64_t(x) * p >> 30;
    return w & 0x80000000u ? -y : y;
  }
  static int Root(uint32_t v) {
    uint32_t r = 0;
    for (uint32_t bit = 1 << 15; bit; bit >>= 1)
      if ((r + bit) * (r + bit) <= v) r += bit;
    return r;
  }
  static int Mix(int a, int b, int u) { return a + int(int64_t(b - a) * u >> 16); }
  // Quanto e' grande, in Q26
  static int Big(int v) { return min(abs(v), 31 << 20) << 6; }
  // Da Q20 a volt: i picchi si arrotondano, e non passano mai i 3 V
  static int Soften(int v) {
    const int y = (constrain(v, -(16 << 20), 16 << 20) >> 4) * 8 / 5, m = abs(y); // Q16
    const int out = (m > 39322 ? 64226 - 620209216 / (m - 14418) : m) * 4608 >> 16;
    return y < 0 ? -out : out;
  }

  // ---- Il cavo in TR1

  // Conta solo se la voce aspetta i trigger. Il piu' corto la apre comunque per 40 ms
  void Trigger() {
    if (Clock(0)) hold = HOLD;
    if (hold > 0) --hold;
    held = waiting ? Gate(0) || hold > 0 : wanted;
    on = held || (waiting && one.amp > ONE / 256);
  }

  // ---- La voce

  // Una persona (o un robot) che canta: le corde, in Q16 dove non e' detto, e il tubo
  struct Singer {
    Singer(uint32_t s, bool t) : seed(s), turn(t) {}

    // Da 0 a 2^31
    __attribute__((always_inline)) inline uint32_t Random() {
      const uint64_t p = uint64_t(seed) * 16807;
      seed = uint32_t(p & 0x7fffffff) + uint32_t(p >> 31);
      if (seed >= 0x7fffffffu) seed -= 0x7fffffffu;
      return seed;
    }
    // Un colpo di corde vocali: si aprono piano e si chiudono in fretta
    __attribute__((always_inline)) inline int Glottis() const {
      const int now = phase >> 16;
      int g = 0;
      if (now < opening) {
        const int x = now * narrow >> 15; // Q15
        g = x * (65536 - 3 * x) >> 10;
      }
      const int d = int(phase - (uint32_t(opening) << 16));
      if (uint32_t(abs(d)) < step) { // lo spigolo va smussato
        const int q = 32768 - (uint32_t(abs(d)) >> 14 << 15) / (step >> 14), bump = q * (q / 2) >> 10;
        g += d < 0 ? bump : -bump;
      }
      return g;
    }
    // Il tubo perde lo 0,7% a campione
    __attribute__((always_inline)) static inline int Fade(int v) { return v - int(int64_t(v) * 29884416 >> 32); }
    // Un passo dell'onda in tutto il tubo
    template <bool fade>
    __attribute__((always_inline)) inline int Flow(int before) {
      int *r = R + 1, *l = L;
      const int *k = bend + 1;
      int n = length - 1;
      for (; n >= 4; n -= 4, r += 4, l += 4, k += 4) {
        before = Piece<fade>(before, r, l, k);
        before = Piece<fade>(before, r + 1, l + 1, k + 1);
        before = Piece<fade>(before, r + 2, l + 2, k + 2);
        before = Piece<fade>(before, r + 3, l + 3, k + 3);
      }
      for (; n > 0; --n) before = Piece<fade>(before, r++, l++, k++);
      return before;
    }
    template <bool fade>
    __attribute__((always_inline)) static inline int Piece(int before, int *r, int *l, const int *k) {
      const int here = *r, from = l[1], sum = before + from, q = int64_t(*k) * (sum * 2) >> 32;
      *r = fade ? Fade(before - q) : before - q;
      *l = fade ? Fade(from + q) : from + q;
      return here;
    }
    int Sing(bool learn); // in fondo: abita nella RAM, che e' piu' svelta della flash

    uint32_t seed;
    volatile int who = MAN;
    int note = 50 * UNIT, jitter = 0;
    uint32_t wobble = 0, drift = 0, phase = 0, phase2 = 1288490189u, phase3 = 2576980378u;
    volatile uint32_t step = 28000000;
    uint32_t step2 = 28126126;
    int amp = 0, force = UNIT, opening = 40632, narrow = ONE30 / 40632, tone = 19661, puff = 2000, lift = 2 * UNIT;
    int warm = 0, slow_air = 0;
    int R[PIECES] = {}, L[PIECES] = {}, bend[PIECES] = {}, area[PIECES] = {}, want[PIECES] = {};
    int length = 16, span = 17 * UNIT;
    int tail[16] = {}, at = 0, far = 3, far_part = 0, mirror = -800000000, lips = 0;
    int blown = ONE, aim = LOG_MEAN;
    int last = 0, high = 0, mean = 3355443, gain = 0, level = 72090;
    volatile int loud = 0;
    bool turn;
  };

  // Ogni 16 campioni: la nota, con Glide e Vibrato, e la voce che si accende e si spegne
  void Pitch(Singer &s) {
    const bool second = &s == &two;
    int cv = smooth[0] >> 8;
    if (abs(cv) < 16) cv = 0;
    const int to = (value[PITCH] + (who == WOMAN ? 12 : 0) + (second ? apart[who] : 0)) * UNIT + cv * 512;
    const int stay = Exp2((30 << 24) - (second ? 17873771 : 23235902) / value[GLIDE]);
    s.note = to + int(int64_t(s.note - to) * stay >> 30);
    s.jitter = (int64_t(s.jitter) * 1041529569 >> 30) + (int64_t(int(s.Random()) - ONE30) * 6442451 >> 30);
    s.wobble += second ? 19378504 : 21440048;
    int now = s.who == ROBOT ? (s.note + UNIT / 2) & ~(UNIT - 1) : s.note + (s.jitter / 10 >> 14);
    now += (Sine(s.wobble) >> 14) * value[VIBRATO] / 100;
    if (second) { // un po' calante, e vaga di qualche centesimo
      s.drift += 1278175;
      now += ((Sine(s.drift) >> 14) * 3932 >> 16) - 3277;
    }
    const uint32_t step = Exp2(constrain(int(int64_t(now - 69 * UNIT) * 64 / 3) + LOG_STEP, LOG_LOW, LOG_HIGH));
    s.step = step;
    s.step2 = step + step / 222;
    // Decay scende di 40 dB nel tempo scritto; a mano si spegne sempre allo stesso modo
    const int pace = held ? (second ? 2376 : 5039) : waiting ? 14485 / value[DECAY] : 1040;
    s.amp += int64_t((held ? ONE : 0) - s.amp) * pace >> 16;
    // Il volume automatico deve sapere quanto fiato c'era, se no alza le code e i colpi corti
    if (s.amp > ONE / 3 && s.loud > 134218) s.blown += int64_t(s.amp - s.blown) * 210 >> 16;
    s.aim = LOG_MEAN - (24 << 24) + QuickLog(s.blown);
  }
  // Breath = la pressione dei polmoni (2-22). Pressed = quanto si stringono le corde
  void Breath(Singer &s) {
    const int P = constrain(value[BREATH] * UNIT / 10 + (smooth[2] >> 8) * 1280 / 9, 2 * UNIT, 22 * UNIT);
    const int Z = constrain(value[PRESSED] * UNIT / 100 + (smooth[3] >> 8) * 64 / 9, 0, UNIT);
    const int low = min(Z * 2, UNIT), up = max(Z * 2 - UNIT, 0);
    const bool quiet = P < 471859; // 7,2
    const int e = quiet ? constrain((P - 144179) / 10, 0, UNIT) : UNIT / 2 + (P - 471859) * 5 / 148;
    int strong = UNIT + (P - 471859) * 3 / 40;
    if (quiet) {
      const int x = constrain((P - 137626) * 10 / 51, 0, UNIT);
      strong = x ? Exp2((16 << 24) - ((16 << 24) - Log2(x)) / 20 * 17) : 0;
    }
    strong = int64_t(strong) * Mix(45875, UNIT, low) >> 16;
    strong = int64_t(strong) * Mix(UNIT, 101581, up) >> 16;
    s.force += (strong - s.force) * 3 / 20;
    s.opening = Mix(Mix(56361, 40632, low), 26214, up) - (e - UNIT / 2) * 3 / 50;
    s.tone = int64_t(Mix(Mix(8520, 19661, low), 40632, up)) * (49152 + e / 2) >> 16;
    const int loose = UNIT - Z, square = int64_t(loose) * loose >> 16;
    s.puff = 983 + int((int64_t(square) * loose >> 16) * 10486 >> 16);
    if (s.who == WOMAN) {
      s.opening = min(s.opening + 4588, 58982);
      s.tone = s.tone * 17 / 20;
      s.puff += 1311;
    } else if (s.who == ROBOT) {
      s.tone = min(int(int64_t(Mix(18350, 62259, Z)) * (55706 + e * 3 / 10) >> 16), 63570);
      s.puff = 0;
    }
    s.lift = UNIT + (17695 << 16) / s.tone;
    s.narrow = ONE30 / s.opening;
  }
  void Vowel() {
    // Dove siamo nel giro delle vocali, e qual e' la piu' vicina
    const int go = ((vowel * 256 + (smooth[1] >> 8) * 4 / 3) % RING + RING) % RING;
    const int away = (go - sung * 1024 + RING + RING / 2) % RING - RING / 2;
    if (abs(away) > 530) {
      sung = ((go + 512) >> 10) % VOWELS;
      if (on) ClockOut(3);
    }
    place = who == ROBOT ? sung * 1024 : go;
  }
  // La forma della bocca, un pezzo alla volta
  void Mouth(Singer &s, int i) {
    const int w = s.who == WOMAN;
    const int pace = &s == &two ? (s.who == ROBOT ? 8842 : 4075) : s.who == ROBOT ? 12805 : 6015;
    if (i < PIECES) {
      const int q = place >> 8, next = (q + 1) % (VOWELS * 4), a = kArea[w][q][i], b = kArea[w][next][i];
      const int target = a * 16 + (b - a) * (place & 255) / 16;
      s.want[i] += int64_t(target - s.want[i]) * pace >> 16;
      s.area[i] += int64_t(s.want[i] - s.area[i]) * 16557 >> 16;
      if (i) {
        const int before = s.area[i - 1] >> 4, here = s.area[i] >> 4;
        s.bend[i] = (before - here) * 8192 / (before + here) * (1 << 18);
      }
    } else if (i == PIECES) {
      const int q = place >> 8, next = (q + 1) % (VOWELS * 4), a = kLength[w][q], b = kLength[w][next];
      const int target = a * 64 + (b - a) * (place & 255) / 4;
      s.span += int64_t(target - s.span) * pace >> 16;
    } else {
      // Il tubo ha un numero intero di pezzi; quello che avanza e' un ritardo con la virgola
      const int pieces = constrain((s.span - UNIT / 2) >> 16, 6, PIECES - 1);
      for (; s.length < pieces; ++s.length) {
        s.R[s.length] = s.R[s.length - 1];
        s.L[s.length] = s.L[s.length - 1];
      }
      s.length = pieces;
      const int root = Root(s.area[s.length - 1]); // Q8
      const int late = constrain(s.span - s.length * UNIT, UNIT / 2, UNIT * 8 / 5) / 128 + root;
      s.far = late >> 8;
      s.far_part = late & 255;
      s.mirror = -constrain(998579896 - root * 419430, 590558003, 998579896);
    }
  }
  // Dente di sega senza spigoli, da 1 a -1
  __attribute__((always_inline)) static inline int Saw(uint32_t p, uint32_t by) {
    int y = int(0x7fffffffu - p) >> 11;
    const bool start = p < by;
    if (start || p > 0u - by) {
      const uint32_t away = start ? p : 0u - p;
      const int q = 32768 - (away >> 14 << 15) / (by >> 14), bump = q * q >> 10;
      y += start ? -bump : bump;
    }
    return y;
  }

  // ---- La lettera: come si muove

  // Un valore (Q16) va verso un altro, tanto piu' in fretta quanto piu' grande e' rate
  static void Follow(int &v, int target, int rate, int dt) {
    v += int64_t(target - v) * min(dt * rate * 983 / 250, UNIT) >> 16;
  }
  void Animate() {
    const uint32_t now = ticks;
    const int dt = min(now - moved, uint32_t(833));
    moved = now;
    clock += dt;
    const int heard = min((one.loud >> 10) * 5, UNIT);
    Follow(strength, heard, heard > strength ? 30 : 12, dt);
    singing = on && strength > 1311;
    if (drawn != sung) { // una vocale nuova salta fuori
      drawn = sung;
      jump = 36045;
    }
    Follow(jump, UNIT, 18, dt);
    run += dt * 438061;
    Follow(ink, singing ? 36045 + strength / 20 * 9 : 0, singing ? 24 : 12, dt);
  }

  // ---- Disegno. I punti vanno prima su una tela, poi sullo schermo. Un pixel = 256

  void Span(int y, int from, int to, bool v) { // compresi i due estremi, in pixel
    if (y < 0 || y > 63) return;
    from = max(from, 0);
    to = min(to, 127);
    for (int x = from; x <= to;) {
      const int word = x >> 5, first = x & 31, last = min(to - word * 32, 31);
      const uint32_t mask = 0xffffffffu << first & 0xffffffffu >> (31 - last);
      if (v) canvas[y][word] |= mask;
      else canvas[y][word] &= ~mask;
      x = (word + 1) * 32;
    }
  }
  void Oval(int cx, int cy, int r) {
    for (int y = (cy - r + 255) >> 8; y * 256 <= cy + r; ++y) {
      const int d = abs(y * 256 - cy) * 1024 / r, k = min(d >> 4, 63); // quanto lontano dal centro, 1024 = al bordo
      const int w = r * (kRound[k] * 16 + (kRound[k + 1] - kRound[k]) * (d - k * 16)) >> 12;
      Span(y, (cx - w + 255) >> 8, (cx + w) >> 8, true);
    }
  }
  // Un pennello tondo che va da un punto all'altro
  void Brush(int x0, int y0, int x1, int y1, int r) {
    const int dx = x1 - x0, dy = y1 - y0, n = max((Root(dx * dx + dy * dy) * 2 + 255) >> 8, 1);
    for (int k = 0; k <= n; ++k) Oval(x0 + dx * k / n, y0 + dy * k / n, r);
  }
  static int Part(int pixels, int u) { return int64_t(pixels) * u >> 16; } // u in Q16

  // Uno squadrato, per lo stampatello
  void Slab(int x0, int y0, int x1, int y1, int r) {
    const int dx = x1 - x0, dy = y1 - y0, n = max((Root(dx * dx + dy * dy) + 255) >> 8, 1);
    for (int k = 0; k <= n; ++k) {
      const int x = x0 + dx * k / n, y = y0 + dy * k / n, from = (x - r + 128) >> 8, to = ((x + r + 128) >> 8) - 1;
      for (int j = (y - r + 128) >> 8; j < (y + r + 128) >> 8; ++j) Span(j, from, to, true);
    }
  }
  // Un punto a t (da 0 a 255) fra p[i] e p[i + 1], su una curva morbida. Un'unita' = 256
  static int Curve(const int8_t (*p)[2], int size, int i, int t, int axis) {
    const int a = p[max(i - 1, 0)][axis], b = p[i][axis], c = p[min(i + 1, size - 1)][axis], d = p[min(i + 2, size - 1)][axis];
    return (((((3 * b - a - 3 * c + d) * t >> 8) + 2 * a - 5 * b + 4 * c - d) * t >> 8) * t + (c - a) * t + 2 * b * 256) / 2;
  }
  // Un tratto: wide (Q8) lo allarga, h e top lo mettono al suo posto, r e' il pennello
  void Line(const uint8_t *line, int wide, int top, int h, int r, bool hand) {
    const int8_t (*p)[2] = kPoint + line[0];
    const int size = line[1], parts = line[2] ? (hand ? 7 : 6) : 1;
    int x0 = 0, y0 = 0;
    for (int k = 0; k <= (size - 1) * parts; ++k) {
      const int i = k / parts, t = k % parts * 256 / parts;
      int x = Curve(p, size, i, t, 0);
      const int v = Curve(p, size, i, t, 1), y = top + h / 100 * v / 256 + h % 100 * v / 25600;
      if (hand) x += (12800 - v) * 3 / 25; // il corsivo pende
      x = 64 * 256 + (x * wide >> 8);
      if (k) {
        if (hand) { // spesso quando scende, sottile quando sale
          const int dx = x - x0, dy = y - y0, down = dy > 0 ? dy * 256 / max(Root(dx * dx + dy * dy), 1) : 0;
          Brush(x0, y0, x, y, max(r * (159 + down / 2) >> 8, 205));
        } else {
          Slab(x0, y0, x, y, r);
        }
      }
      x0 = x;
      y0 = y;
    }
  }

  void Draw() {
    memset(canvas, 0, sizeof(canvas));
    const int r = 256 + Part(1152, ink);
    if (who == ROBOT) {
      for (int i = kCapital[drawn]; i < kCapital[drawn + 1]; ++i) Line(kLine[i], drawn == 3 ? 251 : 320, 8 * 256, 48 * 256, 6 * 256, false);
      Bits();
    } else if (who == WOMAN) {
      const int pen = r * 220 >> 8, h = Part(61 * 256 - 2 * pen, jump), top = 32 * 256 - h / 2;
      Line(kLine[HAND + drawn], 256, top, h, pen, true);
      if (drawn == 0) Oval(68 * 256, top + 512, max(pen, 384));
    } else {
      const int h = Part(62 * 256 - 2 * r, jump);
      for (int i = kCapital[drawn]; i < kCapital[drawn + 1]; ++i) Line(kLine[i], 256, 32 * 256 - h / 2, h, r, false);
    }
    Shake();
  }

  // Il robot: dove passa la lettera ci sono 0 e 1, letti dall'onda della voce
  void Bits() {
    uint32_t cells[10];
    for (int j = 0; j < 10; ++j) {
      cells[j] = 0;
      for (int c = 0; c < 32; ++c) {
        int n = 0;
        for (int y = 0; y < 6; ++y)
          for (uint32_t b = canvas[j * 6 + 2 + y][c >> 3] >> (c & 7) * 4 & 15; b; b &= b - 1) ++n;
        if (n >= 12) cells[j] |= 1u << c;
      }
    }
    memset(canvas, 0, sizeof(canvas));
    int top = 983;
    for (int v : scope) top = max(top, abs(v));
    const int go = clock * 9 / SECOND;
    for (int j = 0; j < 10; ++j)
      for (int c = 0; c < 32; ++c) {
        if (!(cells[j] >> c & 1)) continue;
        const int x = c * 4, y = j * 6 + 3;
        if (ink < UNIT / 4) {
          Span(y + 2, x + 1, x + 1, true);
          continue;
        }
        const int bits = (scope[(c * 3 + j * 11 + go) % BINS] + top) * 9 / top & 1 ? 0x2C97 : 0x7B6F;
        for (int p = 0; p < 15; ++p)
          if (bits >> (14 - p) & 1) Span(y + p / 3, x + p % 3, x + p % 3, true);
      }
  }

  // Dalla tela allo schermo: ogni riga si sposta di lato con l'onda vera della voce
  void Shake() const {
    int wave[BINS], other[BINS], peak = 983;
    for (int i = 0; i < BINS; ++i) wave[i] = scope[i];
    for (int k = 0; k < 3; ++k) { // piu' morbida
      for (int i = 0; i < BINS; ++i) other[i] = wave[i];
      for (int i = 0; i < BINS; ++i) wave[i] = (other[i] * 4 + (other[(i + 1) % BINS] + other[(i + BINS - 1) % BINS]) * 3) / 10;
    }
    for (int v : wave) peak = max(peak, abs(v));
    const int turns = constrain(int(one.step >> 16) * (who == WOMAN ? 74 : 147), 45875, 262144); // quante onde ci stanno
    for (int y = 0; y < 64; ++y) {
      int move = 0;
      if (singing) {
        const int row = who == ROBOT ? (y + 3) / 6 * 6 - 1 : y; // le cifre restano intere
        const uint32_t p = uint32_t(uint16_t((row - 32) * turns / 48 - int(run >> 16))) * BINS;
        const int i = p >> 16, a = wave[i], b = wave[(i + 1) % BINS];
        move = (Part((a + ((b - a) * int(p >> 1 & 32767) >> 15)) * 2304 / peak, strength) + 128) >> 8;
      }
      for (int word = 0; word < 4; ++word)
        for (uint32_t bits = canvas[y][word]; bits; bits &= bits - 1) {
          const int x = word * 32 + __builtin_ctz(bits) + move;
          if (x >= 0 && x < 128) gfxPixel(x, y);
        }
      // Il corsivo arriva fino ai bordi, anche quando si sposta
      if (canvas[y][0] & 1) for (int x = 0; x < move; ++x) gfxPixel(x, y);
      if (canvas[y][3] >> 31) for (int x = 127; x > 127 + move; --x) gfxPixel(x, y);
    }
  }

  void DrawText() const {
    static constexpr const char *kName[PARAMETERS] = {"PITCH", "BREATH", "PRESSED", "VIBRATO", "GLIDE", "VOICE", "DECAY"};
    static constexpr const char *kNote[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    static constexpr const char *kVoice[3] = {"MAN", "WOMAN", "ROBOT"};
    if (naming || choosing) {
      Print(naming ? "VOWELS" : waiting ? "TRIGGER" : "CONTINUOUS", 54);
      return;
    }
    char word[8] = "";
    const int p = parameter, v = value[p];
    if (p == PITCH) {
      strcpy(word, kNote[v % 12]);
      WriteNumber(word + strlen(word), v / 12 - 1 + (value[VOICE] == WOMAN));
    } else if (p == BREATH) {
      WriteNumber(word, v / 10);
      strcat(word, ".");
      WriteNumber(word + strlen(word), v % 10);
    } else if (p == VOICE) {
      strcpy(word, kVoice[v]);
    } else {
      WriteNumber(word, p == DECAY ? v * 20 : v);
    }
    Print(kName[p], 48);
    const int x = Print(word, 56);
    gfxInvert(x - 1, 55, strlen(word) * 4 + 1, 7);
  }
  static void WriteNumber(char *word, int n) {
    if (n >= 1000) *word++ = '0' + n / 1000;
    if (n >= 100) *word++ = '0' + n / 100 % 10;
    if (n >= 10) *word++ = '0' + n / 10 % 10;
    *word++ = '0' + n % 10;
    *word = 0;
  }
  // Caratteri 3x5 su fondo nero, in basso a destra
  static int Print(const char *s, int y) {
    static constexpr char kLetters[] = "#.0123456789ABCDEFGHILMNOPRSTUVWY";
    static constexpr uint16_t kGlyph[] = {0x5F7D, 0x0002, 0x7B6F, 0x2C97, 0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39AA, 0x7252, 0x7BEF, 0x7BCE, 0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x5BED, 0x7497, 0x4927, 0x5FED, 0x6B6D, 0x2B6A, 0x6BA4, 0x6BAD, 0x388E, 0x7492, 0x5B6F, 0x5B6A, 0x5BFD, 0x5A92};
    const int size = strlen(s), left = min(108 - size * 2 + 1, 127 - size * 4);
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

  volatile int vowel = 16; // quarti di vocale
  int parameter = PITCH;
  int value[PARAMETERS] = {50, 72, 50, 0, 60, MAN, 25}; // Decay va a passi di 20 ms
  volatile bool waiting = false; // la voce aspetta i trigger in TR1
  volatile bool wanted = true, on = false;
  volatile bool held = false; // il fiato spinge
  volatile bool choosing = false;
  int hold = 0; // in campioni
  volatile bool naming = false;
  int smooth[4] = {0, 0, 0, 0};
  volatile int who = MAN;
  int8_t apart[3] = {7, 7, 7}; // quanto sta sopra la seconda voce, in semitoni: una quinta

  Singer one{777, false}, two{4242, true}; // a turno: i conti pesanti mai insieme
  uint32_t count = 0;
  int slot = 0;
  int place = 4096;
  volatile int sung = 4; // la vocale piu' vicina
  int16_t scope[BINS] = {}; // un giro dell'onda

  // La lettera
  volatile uint32_t ticks = 0;
  uint32_t moved = 0, clock = 0, run = 0;
  int strength = 0, ink = 0, jump = UNIT, drawn = 4;
  bool singing = false;
  uint32_t canvas[64][4] = {};
  volatile int text_ticks = 0;
};

FASTRUN int Vocali::Singer::Sing(bool learn) {
  // Le corde vocali, o il synth
  const uint32_t step = this->step;
  phase += step;
  const int white = (int(Random()) - ONE30) >> 10;
  int source;
  if (who == ROBOT) {
    phase2 += step2;
    phase3 += step / 2;
    source = (int64_t(Saw(phase, step)) * 27525 + int64_t(Saw(phase2, step2)) * 19661 +
              int64_t(Saw(phase3, step / 2)) * 17039) >> 16;
  } else {
    source = Glottis();
  }
  // Le corde vere non chiudono mai di netto: il suono nasce caldo
  warm += int64_t(source - warm) * tone >> 16;
  slow_air += (white - slow_air) >> 1;
  const bool open = phase >> 16 < uint32_t(opening);
  const int air = white - int(int64_t(slow_air) * 26214 >> 16);
  int breath = int64_t(air) * puff >> 16;
  if (!open) breath = int64_t(breath) * 39322 >> 16;
  source = (int64_t(warm) * lift >> 16) + breath;
  source = int64_t(source) * amp >> 24;

  // Il tubo: un'onda va verso le labbra e una torna, due passi per campione
  const int back = who == ROBOT ? 944892805 : open ? 773094113 : 923417969;
  int64_t sum = 0;
  for (int h = 0; h < 2; ++h) {
    int before = R[0];
    const int start = (int64_t(L[0]) * back >> 30) + source / 2;
    R[0] = h ? Fade(start) : start;
    // Al secondo passo il tubo perde anche un po' di forza
    before = h ? Flow<true>(before) : Flow<false>(before);
    lips += int64_t(before - lips) * 47186 >> 16;
    at = (at + 1) & 15;
    tail[at] = int64_t(lips) * mirror >> 30;
    const int near = tail[(at - far) & 15], next = tail[(at - far - 1) & 15];
    const int end = near + int(int64_t(next - near) * far_part >> 8);
    L[length - 1] = h ? Fade(end) : end;
    sum += int64_t(before) * (ONE30 + mirror) >> 30;
  }

  // Tutte le vocali alla stessa forza; poi ci pensano Breath e Pressed
  const int voice = sum * level >> 16;
  high = int64_t(high + voice - last) * 64553 >> 16;
  last = voice;
  const int out = int64_t(high) * force >> 16;
  loud += int64_t(Big(out) - loud) * 262 >> 16;
  if (learn && loud > 134218) {
    mean += int64_t(Big(voice) - mean) * 858993 >> 32;
    turn = !turn;
    if (turn) return out;
    gain = constrain(gain + (aim - QuickLog(max(mean, 671089))) / 5 * 6, -ONE, LOG_MOST);
    level = QuickExp(gain + (16 << 24)) * 1126 >> 10;
  }
  return out;
}

// Prima del C++17 le tabelle vogliono anche una definizione fuori dalla classe
constexpr uint16_t Vocali::kArea[2][Vocali::VOWELS * 4][Vocali::PIECES];
constexpr int8_t Vocali::kPoint[][2];
constexpr uint8_t Vocali::kLine[][3];
constexpr uint16_t Vocali::kRound[65];
constexpr uint8_t Vocali::kCapital[Vocali::VOWELS + 1];
constexpr uint16_t Vocali::kLength[2][Vocali::VOWELS * 4];
constexpr int Vocali::UNIT;
constexpr int Vocali::ONE;
constexpr int Vocali::ONE30;
constexpr int Vocali::SECOND;
constexpr int Vocali::FIVE;
constexpr int Vocali::HOLD;
constexpr int Vocali::LOG_LOW;
constexpr int Vocali::LOG_HIGH;
constexpr int Vocali::LOG_MOST;
constexpr int Vocali::PIECES;
constexpr int Vocali::VOWELS;

Vocali vocali_instance;

void VOCALI_init() { vocali_instance.BaseStart(); }
static constexpr size_t VOCALI_storageSize() { return sizeof(Vocali::Saved); }
static size_t VOCALI_save(void *storage) {
  const Vocali::Saved s = vocali_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t VOCALI_restore(const void *storage) {
  Vocali::Saved s;
  memcpy(&s, storage, sizeof(s));
  vocali_instance.Restore(s);
  return sizeof(s);
}
void VOCALI_isr() { vocali_instance.BaseController(); }
void VOCALI_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) vocali_instance.Resume();
}
void VOCALI_loop() {}
void VOCALI_menu() { vocali_instance.BaseView(); }
void VOCALI_screensaver() { vocali_instance.DrawFigure(); }

void VOCALI_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_UP) vocali_instance.Wait(false);
  if (event.control == OC::CONTROL_BUTTON_DOWN) vocali_instance.Wait(true);
  if (event.control == OC::CONTROL_BUTTON_L) vocali_instance.Press();
  if (event.control == OC::CONTROL_BUTTON_R) vocali_instance.NextParameter();
}
void VOCALI_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) vocali_instance.TurnVowel(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) vocali_instance.TurnValue(event.value);
}

#endif // ENABLE_APP_VOCALI
