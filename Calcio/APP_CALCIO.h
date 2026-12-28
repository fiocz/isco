// Calcio: kick a modelli fisici con groove, app a tutto schermo per O_C Phazerville (T32)
//
//   Una pelle rotonda con otto modi di vibrare: il punto del colpo decide quali si accendono.
//   Tipo  = elettronico, batteria, organico     Nota = da C1 a C3
//   Coda  = da secca a lunga                    Mazza = da morbida a dura
//   Colpo 2, 3, 4 = quanto sono forti i colpi fantasma tra un kick e l'altro
//   Scia  = dai colpi fantasma a un rombo basso
//   Nota code = la nota del groove rispetto al kick, da un'ottava sotto a un'ottava sopra
//   TR1 = kick   TR2 = mano che ferma la pelle   TR3 = kick in un punto a caso
//   TR4 = clock in sedicesimi, per il groove
//   CV1 = intonazione (1 V/oct)   CV2 = si somma al parametro scelto (6 V = tutta la corsa)
//   A = solo il kick   B = solo la pelle   C = solo il groove   D = inviluppo, da 0 a 3 V
//   Encoder sinistro = quale parametro (premi: sposta il pallino con i due encoder)
//   Encoder destro   = il suo valore   (premi: colpo)
//   Le scritte si vedono solo quando tocchi un comando.
//
// Per attivarla: -DENABLE_APP_CALCIO in platformio.ini e in OC_apps.cpp
//   #include "APP_CALCIO.h"
//   DECLARE_APP('K','K', "Calcio", CALCIO),

#ifdef ENABLE_APP_CALCIO

#include "HSApplication.h"
#include "tideslite.h"

// Conti in numeri interi: il Teensy 3.2 non ha la virgola mobile veloce.
// Q24 vuol dire: 1 vale 2^24. I parametri e le posizioni sono in Q15.
namespace calcio {

static constexpr int ONE = 1 << 24;
static constexpr int FULL = 32768;
static constexpr int MODES = 8;
static constexpr uint32_t QUARTER = 0x40000000u; // 90 gradi

constexpr int Q(double x) { return int(x * ONE + (x < 0 ? -.5 : .5)); }
static inline int Up(int v, int bits) { return int(uint32_t(v) << bits); } // vale anche per i negativi
static inline int Mul(int a, int b) { return int64_t(a) * b >> 24; }
// Da a (t = 0) a b (meta') a c (t = 1)
static inline int Mix(int t, int a, int b, int c) {
  return t < FULL / 2 ? a + int(int64_t(b - a) * t >> 14) : b + int(int64_t(c - b) * (t - FULL / 2) >> 14);
}

// Quanto si muove ogni modo a ogni distanza dal centro, x 2^14 (funzioni di Bessel)
static constexpr int16_t kShape[MODES][61] = {
    {16384, 16378, 16361, 16332, 16292, 16240, 16176, 16102, 16016, 15919, 15811, 15692, 15562, 15421, 15270, 15108, 14937, 14755, 14563, 14362, 14151, 13931, 13702, 13465, 13218, 12964, 12702, 12432, 12154, 11870, 11578, 11280, 10976, 10666, 10351, 10030, 9704, 9374, 9039, 8700, 8358, 8013, 7665, 7314, 6961, 6607, 6251, 5894, 5536, 5178, 4820, 4462, 4105, 3749, 3394, 3041, 2691, 2342, 1997, 1654, 1315},
    {0, 842, 1682, 2518, 3347, 4167, 4975, 5770, 6550, 7312, 8055, 8776, 9474, 10146, 10792, 11408, 11995, 12549, 13071, 13558, 14009, 14423, 14799, 15137, 15436, 15694, 15911, 16088, 16223, 16316, 16368, 16379, 16348, 16276, 16164, 16011, 15819, 15589, 15321, 15016, 14675, 14300, 13892, 13451, 12981, 12482, 11955, 11403, 10828, 10230, 9613, 8977, 8326, 7660, 6982, 6294, 5599, 4897, 4192, 3485, 2779},
    {0, 27, 108, 243, 430, 669, 958, 1295, 1678, 2104, 2571, 3075, 3614, 4184, 4781, 5401, 6040, 6694, 7359, 8031, 8704, 9374, 10038, 10689, 11325, 11941, 12531, 13094, 13623, 14116, 14569, 14978, 15341, 15654, 15916, 16123, 16274, 16367, 16401, 16374, 16287, 16138, 15928, 15658, 15328, 14939, 14492, 13990, 13435, 12828, 12173, 11473, 10730, 9950, 9134, 8287, 7414, 6519, 5605, 4677, 3741},
    {16384, 16354, 16262, 16111, 15900, 15631, 15305, 14925, 14491, 14007, 13476, 12899, 12281, 11625, 10934, 10213, 9464, 8693, 7903, 7098, 6283, 5463, 4641, 3822, 3009, 2208, 1423, 657, -87, -803, -1490, -2143, -2759, -3337, -3872, -4364, -4810, -5208, -5558, -5858, -6107, -6305, -6452, -6549, -6594, -6591, -6539, -6440, -6295, -6108, -5879, -5611, -5308, -4971, -4604, -4209, -3791, -3352, -2896, -2426, -1947},
    {0, 1, 6, 21, 49, 96, 165, 259, 383, 540, 732, 961, 1230, 1540, 1890, 2282, 2715, 3188, 3700, 4248, 4831, 5443, 6083, 6746, 7428, 8123, 8826, 9531, 10234, 10927, 11605, 12262, 12890, 13485, 14040, 14549, 15006, 15407, 15745, 16018, 16220, 16347, 16398, 16369, 16259, 16067, 15791, 15432, 14992, 14471, 13873, 13199, 12453, 11640, 10765, 9833, 8850, 7822, 6757, 5661, 4543},
    {0, 1541, 3067, 4567, 6025, 7429, 8766, 10025, 11194, 12264, 13225, 14069, 14789, 15380, 15836, 16156, 16336, 16377, 16280, 16047, 15681, 15188, 14573, 13844, 13009, 12077, 11058, 9964, 8805, 7595, 6344, 5067, 3775, 2482, 1201, -56, -1277, -2451, -3566, -4612, -5580, -6462, -7249, -7936, -8517, -8989, -9347, -9591, -9721, -9736, -9640, -9435, -9125, -8715, -8213, -7625, -6960, -6226, -5432, -4589, -3706},
    {0, 0, 0, 2, 5, 13, 27, 49, 83, 131, 196, 283, 395, 534, 704, 909, 1151, 1432, 1754, 2120, 2529, 2982, 3478, 4017, 4597, 5215, 5867, 6550, 7259, 7988, 8731, 9482, 10233, 10977, 11705, 12410, 13082, 13714, 14297, 14823, 15284, 15672, 15981, 16203, 16334, 16369, 16303, 16133, 15859, 15479, 14993, 14403, 13712, 12924, 12044, 11077, 10032, 8916, 7739, 6511, 5243},
    {16384, 16309, 16086, 15717, 15208, 14565, 13797, 12915, 11931, 10857, 9709, 8501, 7250, 5972, 4684, 3402, 2143, 922, -245, -1345, -2365, -3292, -4118, -4834, -5433, -5910, -6262, -6489, -6592, -6573, -6436, -6188, -5837, -5392, -4863, -4262, -3602, -2894, -2153, -1393, -627, 132, 870, 1575, 2235, 2840, 3380, 3848, 4237, 4541, 4756, 4882, 4917, 4862, 4720, 4496, 4194, 3822, 3387, 2898, 2365},
};
static constexpr uint8_t kTurns[MODES] = {
    0, 1, 2, 0, 3, 1, 4, 0,
};
// Frequenze dei modi rispetto alla fondamentale, x 2^16: pelle vera e pelle organica
static constexpr int kRatio[MODES] = {
    65536, 104422, 139956, 150435, 173874, 191190, 206798, 235832,
};
static constexpr int kSoftRatio[MODES] = {
    65536, 98304, 131072, 144179, 163840, 190054, 196608, 229376,
};
// Quanto una mazza morbida li smorza, x 2^16
static constexpr int kDamp[MODES] = {
    0, 56101, 107366, 122483, 156299, 181281, 203797, 245685,
};
// Quanto durano rispetto alla fondamentale, in Q24, per i tre tipi
static constexpr int kLength[3][MODES] = {
    {13421773, 8423592, 6284890, 5847119, 5058882, 4600701, 4253480, 3729813},
    {16777216, 11853771, 9347193, 8798552, 7777393, 7163223, 6687250, 5951567},
    {18454938, 15281387, 13206183, 12697701, 11690783, 11043810, 10519121, 9664908},
};
static constexpr uint32_t kExp2[33] = {
    16777216, 17144589, 17520007, 17903645, 18295684, 18696307, 19105703, 19524063,
    19951585, 20388467, 20834917, 21291142, 21757357, 22233781, 22720638, 23218155,
    23726566, 24246111, 24777031, 25319578, 25874004, 26440571, 27019544, 27611195,
    28215802, 28833647, 29465022, 30110222, 30769550, 31443315, 32131834, 32835430,
    33554432,
};
static constexpr int kLog2[33] = {
    0, 2909, 5732, 8473, 11136, 13727, 16248, 18704, 21098, 23433, 25711, 27936,
    30109, 32234, 34312, 36346, 38336, 40286, 42196, 44068, 45904, 47705, 49472, 51207,
    52911, 54584, 56229, 57845, 59434, 60997, 62534, 64047, 65536,
};
// Un quarto di seno, da 0 a 90 gradi
static constexpr int16_t kQuarterSine[66] = {
    0, 804, 1608, 2410, 3212, 4011, 4808, 5602, 6393, 7179, 7962, 8739,
    9512, 10278, 11039, 11793, 12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530,
    18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594, 23170, 23731, 24279, 24811,
    25329, 25832, 26319, 26790, 27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
    30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971, 32137, 32285, 32412, 32521,
    32609, 32678, 32728, 32757, 32767, 32767,
};
// Tangente iperbolica da 0 a 4
static constexpr int16_t kTanh[129] = {
    0, 1024, 2045, 3063, 4075, 5079, 6073, 7056, 8025, 8980, 9919, 10840,
    11742, 12625, 13486, 14325, 15142, 15936, 16706, 17451, 18173, 18869, 19541, 20189,
    20812, 21411, 21986, 22537, 23065, 23570, 24053, 24515, 24955, 25375, 25775, 26156,
    26518, 26863, 27190, 27501, 27796, 28075, 28340, 28592, 28829, 29054, 29267, 29469,
    29659, 29839, 30009, 30169, 30321, 30464, 30599, 30726, 30846, 30959, 31066, 31166,
    31261, 31350, 31435, 31514, 31588, 31658, 31725, 31787, 31845, 31900, 31952, 32001,
    32047, 32090, 32131, 32169, 32205, 32239, 32270, 32300, 32328, 32355, 32380, 32403,
    32425, 32446, 32465, 32483, 32500, 32516, 32531, 32546, 32559, 32572, 32583, 32595,
    32605, 32615, 32624, 32633, 32641, 32648, 32656, 32662, 32669, 32675, 32680, 32685,
    32690, 32695, 32699, 32703, 32707, 32711, 32714, 32717, 32720, 32723, 32726, 32728,
    32731, 32733, 32735, 32737, 32739, 32740, 32742, 32744, 32745,
};
// Cali fissi, x 2^32: gonfiarsi dell'organico, mano, raccordo tra due colpi, rombo che si spegne
static constexpr int kRiseLoss = 10723793;
static constexpr int kFallLoss = 2711700;
static constexpr int kHandLoss = 32091121;
static constexpr int kRestLoss = 209463941;
static constexpr int kFastLoss = 63942463;

// Da -1 a 1, x 2^23
static int Sine(uint32_t p) {
  const uint32_t half = p & 0x7fffffffu;
  const uint32_t q = half <= QUARTER ? half : 0x80000000u - half;
  const uint32_t i = q >> 24;
  const int a = kQuarterSine[i];
  const int v = (a << 8) + (((kQuarterSine[i + 1] - a) * int((q >> 8) & 0xffff)) >> 8);
  return (p & 0x80000000u) ? -v : v;
}
// 2^x, x in Q16 da -24 a 6,9; risultato in Q24
static int Exp2(int x) {
  const int whole = x >> 16, i = (x >> 11) & 31;
  const uint32_t v = kExp2[i] + ((kExp2[i + 1] - kExp2[i]) >> 11) * (x & 2047); // Q24
  return whole >= 0 ? v << whole : whole < -24 ? 0 : v >> -whole;
}
// Logaritmo in base 2 di un Q24, in Q16
static int Log2(uint32_t v) {
  if (!v) return -24 * 65536;
  const int zeros = __builtin_clz(v);
  const uint32_t m = v << zeros; // da 2^31 a 2^32
  const int i = (m >> 26) & 31;
  return (7 - zeros) * 65536 + kLog2[i] + int((kLog2[i + 1] - kLog2[i]) * int((m >> 10) & 0xffff) >> 16);
}
// Ingresso in Q19, uscita in Q15
static int Tanh(int x) {
  const int n = abs(x), i = n >> 14;
  const int v = i >= 128 ? 32767 : kTanh[i] + ((kTanh[i + 1] - kTanh[i]) * (n & 16383) >> 14);
  return x < 0 ? -v : v;
}
static uint32_t Root(uint32_t v) {
  uint32_t r = 0;
  for (uint32_t bit = 1u << 30; bit; bit >>= 2) {
    if (v >= r + bit) {
      v -= r + bit;
      r = (r >> 1) + bit;
    } else {
      r >>= 1;
    }
  }
  return r;
}
// Quanto si perde a ogni campione (x 2^32) se il suono cala di e volte in n campioni (Q8)
static int Loss(uint32_t n) {
  const uint32_t y = n >= 65536 ? 0xffffffffu / (n >> 4) << 4 : 0xffffffffu / n << 8;
  const uint32_t y2 = uint64_t(y) * y >> 32;
  return y - y2 / 2 + uint32_t(uint64_t(y2) * y >> 32) / 6;
}
static inline int Lose(int v, int loss) { return v - int(int64_t(v) * loss >> 32); }
static constexpr int Samples(double ms) { return int(ms * 16.667 * 256 + .5); } // Q8

class Noise {
public:
  uint32_t Next() {
    state ^= state << 13;
    state ^= state >> 17;
    return state ^= state << 5;
  }
  int Signed() { return int32_t(Next() ^ 0x80000000u) >> 7; } // da -1 a 1, Q24
  int Positive() { return Next() >> 8; }                      // da 0 a 1, Q24
private:
  uint32_t state = 2463534242u;
};

enum { TIPO, NOTA, CODA, MAZZA };

class Voice {
public:
  explicit Voice(int count) : modes(count) {}

  // v = i quattro parametri del kick; x, y = punto del colpo; level = forza
  void Hit(const int *v, int x, int y, int level, Noise &noise) {
    const int t = v[TIPO], hard = v[MAZZA] << 9;
    const int organic = max(0, t - FULL / 2) << 10;
    // Organico: due colpi non sono mai uguali
    x += Mul(Mul(Q(.08), organic), noise.Signed()) >> 9;
    y += Mul(Mul(Q(.08), organic), noise.Signed()) >> 9;
    const int far = Root(x * x + y * y), r = min(far, 30147), wide = min(far, FULL);

    // Quanto si accende ogni modo. Si ascolta un po' di lato: ogni punto e' diverso
    int turn[5] = {FULL, 0, 0, 0, 0};
    if (far) {
      const int c = (y * 27044 + x * 18503) / far;
      turn[1] = c;
      turn[2] = (c * c >> 14) - FULL;
      turn[3] = (c * turn[2] >> 14) - c;
      turn[4] = (turn[2] * turn[2] >> 14) - FULL;
    }
    const int bright = Mix(t, Q(.15) + r * 922, Q(1.5), Q(1.7));
    const int soft = Q(1.15) - Mul(Q(1.05), hard);
    int a[MODES], sum = 0;
    for (int i = 0; i < modes; ++i) {
      const int at = r >> 9;
      const int s = kShape[i][at] + ((kShape[i][at + 1] - kShape[i][at]) * (r & 511) >> 9);
      a[i] = s * turn[kTurns[i]] >> 5;
      if (i) a[i] = Mul(Mul(a[i], Exp2(-int(int64_t(kDamp[i]) * soft >> 24))), bright);
      else a[i] = max(Mix(t, Q(.25), Q(.2), Q(.15)), a[i]);
      sum += abs(a[i]);
    }
    int gain = Exp2(-int(int64_t(Log2(sum)) * 45875 >> 16)); // somma alla -0,7
    gain = Mul(Mul(gain, ONE - Mul(Mul(Q(.12), organic), noise.Positive())), level);
    detune = ONE + Mul(Mul(Q(.015), organic), noise.Signed());

    const int tail = Mul(Mul(Samples(60), Exp2(int64_t(v[CODA]) * 283244 >> 15)), Mix(t, ONE, Q(.6), Q(.75)));
    for (int i = 0; i < modes; ++i) {
      ratio[i] = Mix(t, kRatio[i], kRatio[i], kSoftRatio[i]);
      phase[i] = 0;
      ring[i] = Up(Mul(a[i], gain), 4);
      ring_loss[i] = Loss(i ? Mul(tail, Mix(t, kLength[0][i], kLength[1][i], kLength[2][i])) : tail);
    }

    // Intonazione: uno schiocco rapidissimo, poi la discesa; l'organico si gonfia e ricade
    bend = Exp2(Mix(t, 82774, -113835, -200472)) << 4;
    bend_loss = Loss(Mix(t, Samples(38), Samples(32), Samples(50)));
    snap = Exp2(Mix(t, 183983, 9011, -283244)) << 4;
    snap_loss = Loss(Mix(t, Samples(6), Samples(5), Samples(8)));
    hump = Mix(t, 0, 0, Q(.75));
    rise = fall = ONE << 4;
    rise_loss = kRiseLoss;
    fall_loss = kFallLoss;

    // Seconda risonanza: niente, poi la pelle davanti, poi l'aria nel petto
    second_ratio = Mix(t, 65536, 111411, 32768);
    second_phase = 0;
    second = Mul(Mul(Mix(t, 0, Q(.5), Q(.6)), gain), max(Q(.3), abs(a[0]))) << 4;
    second_loss = Loss(Mul(tail, Mix(t, ONE, Q(.55), ONE)));

    // Aria: il fusto della batteria, il respiro dell'organico
    air_cut = ONE - Exp2(-Exp2(Mix(t, -144218, -184948, -139605)) / 256);
    air = Mul(Mul(Mul(level, Mix(t, 0, Q(.3), Q(.24))), ONE + wide * 154), OverRoot(Q(1.6), air_cut)) << 4;
    air_loss = Loss(Mix(t, Samples(10), Samples(32), Samples(75)));
    air_rise = Rise(Mix(t, Samples(1), Samples(3), Samples(14)));
    air_open = 0;

    const int gentle = ONE - hard;
    rise_step = Rise(Mix(t, Samples(.3), Samples(.3) + Mul(Samples(2), gentle), Samples(3) + Mul(Samples(9), gentle)));
    open = 0;

    // Il rumore della mazza; il taglio e' gia' moltiplicato per 2 pi / ln 2
    const int cut = Mix(t, Log2(Q(2.44743)), Log2(Q(.70703) + Mul(Q(2.28427), hard)), Log2(Q(.19036) + Mul(Q(.59826), hard)));
    click_cut = ONE - Exp2(-Exp2(cut) / 256);
    click = Mul(Mul(Mul(level, Mix(t, Q(.3), Q(.8), Q(.22))), Mul(Q(.25) + Mul(Q(.75), hard), ONE + (wide << 8))),
                OverRoot(Q(1.5), click_cut)) << 4;
    click_loss = Loss(Mul(Mix(t, Samples(1.6), Samples(6), Samples(18)), Q(1.3) - Mul(Q(.6), hard)));

    const int drive = Mix(t, Q(1.9), Q(1.5), Q(1.6));
    push = Mul(drive, Q(1.25)) >> 8;                    // Q16
    even = (32768 << 14) / max(Tanh(drive >> 5), 29491); // Q14
    fresh = true;
  }

  // Una mano ferma la pelle in pochi millisecondi
  void Choke() {
    int *all[] = {&second_loss, &air_loss, &click_loss};
    for (int *loss : all) *loss += Lose(kHandLoss, *loss);
    for (int i = 0; i < modes; ++i) ring_loss[i] += Lose(kHandLoss, ring_loss[i]);
  }

  // Un campione, da -1 a 1 in Q15; note = passo di fase della fondamentale
  int Tick(uint32_t note, Noise &noise) {
    const uint32_t bent = ONE + (bend >> 4) + (snap >> 4) + int(int64_t(hump) * (fall - rise) >> 28);
    const uint64_t wide = (uint64_t(note) * uint32_t(detune) >> 24) * bent >> 24;
    const uint32_t step = min(wide, uint64_t(0xffffffffu));
    bend = Lose(bend, bend_loss);
    snap = Lose(snap, snap_loss);
    rise = Lose(rise, rise_loss);
    fall = Lose(fall, fall_loss);
    open = min(ONE * 64, open + rise_step);

    int64_t body = 0;
    int loudest = 0;
    for (int i = 0; i < modes; ++i) {
      const uint64_t s = uint64_t(step) * ratio[i] >> 16;
      phase[i] += uint32_t(s);
      const int e = ring[i];
      if (s < 1932735283u) body += int64_t(Sine(phase[i])) * e; // sopra 0,45 del campionamento tace
      loudest = max(loudest, abs(e));
      ring[i] = Lose(e, ring_loss[i]);
    }
    second_phase += uint32_t(uint64_t(step) * second_ratio >> 16);
    body += int64_t(Sine(second_phase)) * second;
    second = Lose(second, second_loss);

    const int z = Up(noise.Signed(), 5); // Q29
    n1 += int64_t(z - n1) * click_cut >> 24;
    a1 += int64_t(z - a1) * air_cut >> 24;
    a2 += int64_t(a1 - a2) * air_cut >> 24;
    air_open = min(ONE * 64, air_open + air_rise);
    n2 += int64_t(n1 - n2) * click_cut >> 24;
    int c = (int64_t(n2) * click >> 38) + ((int64_t(a2) * air >> 32) * air_open >> 36); // Q19
    click = Lose(click, click_loss);
    air = Lose(air, air_loss);

    int b = (body >> 32) * open >> 30; // Q19
    // Il colpo nuovo parte da dove era il vecchio, senza scrocchi
    if (fresh) {
      rest = last - b;
      click_rest = last_click - c;
      fresh = false;
    }
    b += rest;
    c += click_rest;
    rest = Lose(rest, kRestLoss);
    click_rest = Lose(click_rest, kRestLoss);
    last = b;
    last_click = c;
    loud = min(FULL, int(int64_t(loudest) * 52429 >> 28)); // x 1,6
    skin = Shout(b);
    return Shout(b + c);
  }

  int skin = 0, loud = 0;

  static int OverRoot(int a, int b) { return Mul(a, Exp2(-Log2(b) / 2)); }

private:
  static int Rise(uint32_t n) { return 0x40000000u / n << 8; } // quanto sale a ogni campione, Q30
  int Shout(int x) const {
    const int v = Tanh(int64_t(x) * push >> 16) * even >> 14;
    return constrain(v, -32767, 32767);
  }

  const int modes;
  uint32_t phase[MODES] = {}, ratio[MODES] = {}, second_phase = 0, second_ratio = 0;
  int ring[MODES] = {}, ring_loss[MODES] = {}, second = 0, second_loss = 0; // ampiezze in Q28
  int detune = ONE, bend = 0, bend_loss = 0, snap = 0, snap_loss = 0;
  int hump = 0, rise = 0, rise_loss = 0, fall = 0, fall_loss = 0;
  int open = 0, rise_step = 0;
  int air = 0, air_loss = 0, air_cut = 0, air_open = 0, air_rise = 0;
  int click = 0, click_loss = 0, click_cut = 0;
  int n1 = 0, n2 = 0, a1 = 0, a2 = 0;
  int push = 0, even = 0, rest = 0, click_rest = 0, last = 0, last_click = 0;
  bool fresh = false;
};

} // namespace calcio

class Calcio : public HSApplication {
public:
  enum { TIPO, NOTA, CODA, MAZZA, COLPO2, COLPO3, COLPO4, SCIA, NOTA_CODE, PARAMETERS };
  static constexpr int STORED = 8;
  static constexpr int FULL = calcio::FULL;

  struct Saved {
    // Nota code sta nei bit liberi: tre sopra la nota, due sopra 'up'. I salvataggi di prima restano validi
    uint8_t value[STORED];
    uint8_t across; // posizione da 0 a 18, poi tre bit per il parametro scelto
    uint8_t up;     // posizione da 0 a 18, due bit di Nota code, il quarto bit del parametro
  };

  void Start() {}
  void Resume() {}

  void Controller() {
    if (text_ticks > 0) --text_ticks;
    if (hit_age < LONG_AGO) ++hit_age;
    if (tap_age < LONG_AGO) ++tap_age;
    ++ticks;

    // Un filo di inerzia toglie il fruscio dell'ingresso; arriva in circa 1 ms
    cv += (In(0) * 256 - cv) / 4;
    if (Clock(3)) Sixteenth(); // prima del kick: se arrivano insieme vince il kick
    if (Clock(1)) Hand();
    const bool anywhere = Clock(2);
    if (Clock(0) || anywhere || hit_request) {
      hit_request = false;
      Kick(anywhere);
    }
    Tick();
  }

  void Kick(bool anywhere) {
    int v[PARAMETERS];
    Read(v);
    int x = ball_x * FULL / 10, y = ball_y * FULL / 10;
    if (anywhere) {
      const uint32_t angle = noise.Next();
      const int r = int(calcio::Root(noise.Next() >> 2)) * 9 / 10;
      x = int64_t(calcio::Sine(angle + calcio::QUARTER)) * r >> 23;
      y = int64_t(calcio::Sine(angle)) * r >> 23;
    }
    kick.Hit(v, x, y, calcio::ONE, noise);
    note = v[NOTA];
    type = v[TIPO];
    hit_x = x;
    hit_y = y;
    hit_age = 0;
    // Il kick rimette in fila i colpi e zittisce il rombo
    since_hit = 0;
    step = 0;
    wait = -1;
    aim = 0;
    speed = calcio::kFastLoss;
  }

  void Hand() {
    kick.Choke();
    ghost.Choke();
    aim = 0;
    speed = calcio::kFastLoss;
  }

  void Sixteenth() {
    if (since_clock > 333 && since_clock < 33334) gap = since_clock;
    since_clock = 0;
    if (since_hit > EDGE) wait = EDGE; // aspetta 3 ms: forse arriva il kick
  }

  void Tick() {
    if (since_hit < LONG_AGO) ++since_hit;
    if (since_clock < LONG_AGO) ++since_clock;
    if (wait >= 0 && wait-- == 0) Tap();
    if (since_clock > gap * 5 / 2) aim = 0; // clock fermo: il rombo si spegne

    const uint32_t increment = Increment(0);
    const uint32_t low = tails ? Increment(tails) : increment;
    const int a = kick.Tick(increment, noise);

    rumble += int64_t(aim - rumble) * speed >> 32;
    const int z = calcio::Up(rumble_noise.Signed(), 5);
    int g = 0;
    if (rumble > 107374) {
      rumble_phase += low;
      r1 += int64_t(z - r1) * rumble_cut >> 24;
      r2 += int64_t(r1 - r2) * rumble_cut >> 24;
      const int s = (int64_t(calcio::Sine(rumble_phase)) * rumble_sub >> 28) + (int64_t(r2) * rumble_air >> 34);
      g = int64_t(calcio::Tanh(s)) * Rumble() * 22938 >> 30; // x 0,7
    }
    g += ghost.Tick(low, noise); // fuori da constrain, che ripeterebbe il conto
    g = constrain(g, -32767, 32767);

    // Kick e groove escono separati, cosi' ognuno ha il suo mixer e i suoi effetti
    Out(0, ToCV(a));
    Out(1, ToCV(kick.skin));
    Out(2, ToCV(g));
    Out(3, ToCV(min(kick.loud, 32767)));
  }

  void Tap() {
    step = (step + 1) & 3;
    int v[PARAMETERS];
    Read(v);
    const int level = step ? v[COLPO2 + step - 1] : 0;
    const uint32_t trail = uint32_t(v[SCIA]) << 15; // un quarto di giro
    trail_gain = calcio::Sine(trail) >> 8;
    if (level) tails = ((v[NOTA_CODE] * 3072 + 16384) >> 15) - 1536;
    aim = level << 15;
    speed = calcio::Loss(gap * 77); // 0,3 volte il passo
    SetRumble();

    const int strength = int64_t(level) * calcio::Sine(trail + calcio::QUARTER) >> 23;
    if (strength < 655) return;
    int x, y;
    Spot(step - 1, x, y);
    v[CODA] = v[CODA] * 3 / 5;
    ghost.Hit(v, x, y, strength * 384, noise); // x 0,75
    tap_x = x;
    tap_y = y;
    tap_level = strength;
    tap_age = 0;
  }

  // Ogni colpo fantasma batte in un altro punto, attorno al pallino
  void Spot(int n, int &x, int &y) const {
    static constexpr int kX[3] = {14189, 0, -14189}, kY[3] = {-8192, 16384, -8192};
    x = ball_x * FULL / 10 + kX[n];
    y = ball_y * FULL / 10 + kY[n];
    const int r = calcio::Root(uint32_t(x * x) + uint32_t(y * y));
    if (r > 29491) {
      x = x * 29491 / r;
      y = y * 29491 / r;
    }
  }

  void View() {
    DrawDrum();
    if (text_ticks > 0) DrawText();
    DrawGroove();
  }
  void Screensaver() {
    DrawDrum();
    DrawGroove();
  }

  void TurnLeft(int direction) {
    direction = direction > 0 ? 1 : -1;
    if (moving) Move(direction, 0);
    else parameter = (parameter + direction + PARAMETERS) % PARAMETERS;
    Show();
  }
  void TurnRight(int direction) {
    direction = direction > 0 ? 1 : -1;
    const int p = parameter;
    if (moving) Move(0, direction);
    else value[p] = constrain(value[p] + direction * (Highest(p) == 24 ? 1 : 5), 0, Highest(p));
    Show();
  }
  void ToggleMoving() {
    moving = !moving;
    Show();
  }
  void RequestHit() { hit_request = true; }

  Saved Save() const {
    Saved s;
    const int shift = (value[NOTA_CODE] - 12) & 31;
    for (int i = 0; i < STORED; ++i) s.value[i] = value[i];
    s.value[NOTA] |= (shift & 7) << 5;
    s.across = (ball_x + 9) | (parameter & 7) << 5;
    s.up = (ball_y + 9) | (shift >> 3) << 5 | (parameter >> 3) << 7;
    return s;
  }
  void Restore(const Saved &s) {
    for (int i = 0; i < STORED; ++i) value[i] = min(int(i == NOTA ? s.value[i] & 31 : s.value[i]), Highest(i));
    const int shift = s.value[NOTA] >> 5 | (s.up >> 5 & 3) << 3; // da -16 a 15
    value[NOTA_CODE] = max(0, 12 + (shift > 15 ? shift - 32 : shift));
    value[NOTA_CODE] = min(value[NOTA_CODE], 24);
    parameter = (s.across >> 5 | s.up >> 7 << 3) % PARAMETERS;
    const int x = (s.across & 31) - 9, y = (s.up & 31) - 9;
    const bool inside = x * x + y * y <= EDGE_OF_SKIN;
    ball_x = inside ? x : 0;
    ball_y = inside ? y : 0;
    note = Position(NOTA);
    type = Position(TIPO);
  }

private:
  static constexpr int PITCH_MAX = 9 * 1536;
  static constexpr int TEXT_TIME = 16667 * 5 / 2; // 2,5 secondi
  static constexpr int LONG_AGO = 1 << 24;
  static constexpr int EDGE = 50;                 // 3 ms
  static constexpr int EDGE_OF_SKIN = 86;         // raggio 9,3 al quadrato
  static constexpr int CENTER_X = 64, CENTER_Y = 31;

  static int Highest(int p) { return p == NOTA || p == NOTA_CODE ? 24 : 100; }
  int Position(int p) const { return (value[p] * FULL + Highest(p) / 2) / Highest(p); }
  void Read(int *v) {
    for (int i = 0; i < PARAMETERS; ++i) v[i] = Position(i);
    Modulate(v[parameter], 1, 0, FULL);
  }
  static int ToCV(int v) { return v * HSAPPLICATION_3V / 32767; }
  int Rumble() const { return int64_t(rumble) * trail_gain >> 30; } // Q15

  uint32_t Increment(int shift) const {
    const int pitch = 2 * 1536 + ((note * 3072 + 16384) >> 15) + ((cv + 128) >> 8) + shift;
    return ComputePhaseIncrement(constrain(pitch, 0, PITCH_MAX));
  }

  // Il timbro del rombo segue tipo e nota
  void SetRumble() {
    const uint32_t increment = Increment(tails);
    rumble_cut = min(uint32_t(calcio::Q(.3)), uint32_t(uint64_t(increment) * 905907 >> 24)); // 2 pi x 2,2
    rumble_sub = calcio::Mix(type, calcio::ONE, calcio::Q(.75), calcio::Q(.6));
    rumble_air = calcio::Voice::OverRoot(calcio::Mix(type, calcio::Q(1.1), calcio::Q(1.5), calcio::Q(2)), rumble_cut);
  }

  void Move(int dx, int dy) {
    const int x = ball_x + dx, y = ball_y + dy;
    if (x * x + y * y > EDGE_OF_SKIN) return;
    ball_x = x;
    ball_y = y;
  }
  void Show() { text_ticks = TEXT_TIME; }

  static int Round(int v) { return (v + 128) >> 8; } // da Q8 a pixel

  // Cerchio per punti, misure in Q8; sulla pelle si ferma al bordo
  static void Ring(int cx, int cy, int r, bool inside, bool dashed) {
    const int n = max(8, (r * 7 + 255) >> 8);
    const uint32_t turn = 0xffffffffu / n;
    int x0 = -1, y0 = -1;
    uint32_t angle = 0;
    for (int i = 0; i < n; ++i, angle += turn) {
      const int x = Round(cx + (int64_t(calcio::Sine(angle + calcio::QUARTER)) * r >> 23));
      const int y = Round(cy + (int64_t(calcio::Sine(angle)) * r >> 23));
      if (x == x0 && y == y0) continue;
      x0 = x;
      y0 = y;
      if (dashed && ((x + y) & 1)) continue;
      const int dx = x - CENTER_X, dy = y - CENTER_Y;
      if (inside && dx * dx + dy * dy > 676) continue;
      gfxPixel(x, y);
    }
  }
  static void Disc(int cx, int cy, int r, bool full) {
    for (int y = -r; y <= r; ++y)
      for (int x = -r; x <= r; ++x) {
        const int d = 5 * (x * x + y * y);
        if (d > 5 * r * r + 3 * r) continue;
        if (full || d > 5 * (r - 1) * (r - 1) + 3 * (r - 1)) gfxPixel(Round(cx) + x, Round(cy) + y);
        else graphics.clearRect(Round(cx) + x, Round(cy) + y, 1, 1);
      }
  }
  // Dal punto sulla pelle (Q15) allo schermo (Q8): il pallino resta sempre dentro
  static int ScreenX(int x) { return (CENTER_X << 8) + (x * 21 >> 7); }
  static int ScreenY(int y) { return (CENTER_Y << 8) - (y * 21 >> 7); }

  void DrawDrum() const {
    Ring(CENTER_X << 8, CENTER_Y << 8, 30 << 8, false, false);
    Ring(CENTER_X << 8, CENTER_Y << 8, 27 << 8, false, false);
    for (int i = 0; i < 8; ++i) { // i tiranti
      const uint32_t a = i * 0x20000000u + 0x10000000u;
      const int c = calcio::Sine(a + calcio::QUARTER) >> 7, s = calcio::Sine(a) >> 7; // Q16
      for (int k = 27; k <= 31; ++k)
        for (int w = -1; w <= 1; ++w) gfxPixel(CENTER_X + ((k * c - w * s + 32768) >> 16), CENTER_Y + ((k * s + w * c + 32768) >> 16));
    }
    gfxLine(40, 51, 32, 63);
    gfxLine(41, 52, 34, 63);
    gfxLine(88, 51, 96, 63);
    gfxLine(87, 52, 94, 63);

    const int age = hit_age, x = ScreenX(hit_x), y = ScreenY(hit_y);
    if (age < 11667 && kick.loud > 655) {
      for (int k = 0; k < 3; ++k) { // le onde partono dal colpo
        const int r = (age - k * 1167) * 1690 / 1000 + 1280;
        if (r > 1280 && r < 56 * 256) Ring(x, y, r, true, k > 0 || r > 30 * 256);
      }
    }
    if (age < 2667) Disc(x, y, age < 833 ? 6 : age < 1667 ? 5 : 4, true);
    else Disc(ScreenX(ball_x * FULL / 10), ScreenY(ball_y * FULL / 10), 3, false);
  }

  // Pallini piccoli dove battono i colpi fantasma, e la pelle che trema con il rombo
  void DrawGroove() const {
    if (tap_age < 2167) Disc(ScreenX(tap_x), ScreenY(tap_y), tap_age < 1167 ? 1 + ((tap_level * 2 + 16384) >> 15) : 1, true);
    if (text_ticks > 0 && !moving && parameter >= COLPO2 && parameter <= COLPO4) {
      int x, y;
      Spot(parameter - COLPO2, x, y);
      Disc(ScreenX(x), ScreenY(y), 2, false);
    }
    const int shake = Rumble();
    if (shake > 983) {
      const uint32_t now = ticks;
      const int swing = calcio::Sine(now * 1271500u) >> 8;
      for (int i = 1; i < 96; i += 2) {
        const uint32_t a = i * 44739243u;
        const int wave = (calcio::Sine(a * 7 + now * 2050800u) >> 8) * swing >> 15;
        const int r = 24 * 256 + ((shake * wave >> 15) * 666 >> 15);
        gfxPixel(Round((CENTER_X << 8) + (int64_t(calcio::Sine(a + calcio::QUARTER)) * r >> 23)),
                 Round((CENTER_Y << 8) + (int64_t(calcio::Sine(a)) * r >> 23)));
      }
    }
  }

  void DrawText() const {
    static constexpr const char *kName[PARAMETERS] = {"TIPO", "NOTA", "CODA", "MAZZA", "COLPO 2", "COLPO 3", "COLPO 4", "SCIA", "NOTA CODE"};
    static constexpr char kNotes[] = "C C#D D#E F F#G G#A A#B ";
    char word[6];
    if (moving) {
      Print("PALLINO", 1, false);
      word[0] = 'X';
      Number(word + 1, ball_x);
      Print(word, 8, true);
      word[0] = 'Y';
      Number(word + 1, ball_y);
      Print(word, 16, true);
      return;
    }
    const int p = parameter, v = value[p];
    if (p == NOTA) {
      char *c = word;
      *c++ = kNotes[v % 12 * 2];
      if (kNotes[v % 12 * 2 + 1] == '#') *c++ = '#';
      *c++ = '1' + v / 12;
      *c = 0;
    } else if (p == NOTA_CODE) {
      if (v > 12) word[0] = '+';
      Number(word + (v > 12), v - 12);
    } else {
      Number(word, v);
    }
    Print(kName[p], 1, false);
    Print(word, 8, true);
    if (p == TIPO) Print(v < 25 ? "ELETTRO" : v < 75 ? "BATTERIA" : "ORGANICO", 16, false);
    if (p == SCIA) Print(v < 35 ? "COLPI" : v > 65 ? "ROMBO" : "MISTO", 16, false);
  }
  static void Number(char *c, int v) {
    const int n = abs(v);
    if (v < 0) *c++ = '-';
    if (n >= 100) *c++ = '1';
    if (n >= 10) *c++ = '0' + n / 10 % 10;
    *c++ = '0' + n % 10;
    *c = 0;
  }
  // Caratteri 3x5, piu' piccoli di quelli del modulo
  static void Print(const char *s, int y, bool inverted) {
    static constexpr char kLetters[] = "SABCDEGILMNOPRTFXYZ#0123456789-+";
    static constexpr uint16_t kGlyph[] = {
        0x388e, 0x2bed, 0x6bae, 0x3923, 0x6b6e, 0x79a7, 0x396b, 0x7497, 0x4927, 0x5fed, 0x6b6d, 0x2b6a,
        0x6ba4, 0x6bad, 0x7492, 0x79a4, 0x5aad, 0x5a92, 0x72a7, 0x5f7d, 0x7b6f, 0x2c97, 0x62a7, 0x628e,
        0x5bc9, 0x798e, 0x39aa, 0x7252, 0x7bef, 0x7bce, 0x1c0, 0x5d0,
    };
    const int w = strlen(s) * 4 + 1;
    graphics.clearRect(0, y - 1, w, 7);
    for (int c = 0; s[c]; ++c) {
      const char *at = strchr(kLetters, s[c]);
      if (!at) continue;
      const int bits = kGlyph[at - kLetters];
      for (int p = 0; p < 15; ++p)
        if (bits >> (14 - p) & 1) gfxPixel(1 + c * 4 + p % 3, y + p / 3);
    }
    if (inverted) gfxInvert(0, y - 1, w, 7);
  }

  int value[PARAMETERS] = {0, 7, 45, 40, 35, 70, 50, 30, 12};
  int parameter = 0;
  int ball_x = 0, ball_y = 0; // da -9 a 9
  bool moving = false;
  volatile bool hit_request = false;

  calcio::Noise noise, rumble_noise;
  calcio::Voice kick{calcio::MODES}, ghost{calcio::MODES / 2}; // i colpi fantasma usano meta' dei modi
  int cv = 0, note = 7 * FULL / 24, type = 0, tails = 0;
  int since_hit = LONG_AGO, since_clock = LONG_AGO, gap = 2083, wait = -1, step = 0;
  int rumble = 0, aim = 0, speed = 0, trail_gain = 0; // rumble e aim in Q30
  int rumble_cut = 0, rumble_sub = 0, rumble_air = 0, r1 = 0, r2 = 0;
  uint32_t rumble_phase = 0;

  volatile uint32_t ticks = 0;
  volatile int hit_age = LONG_AGO, hit_x = 0, hit_y = 0;
  volatile int tap_age = LONG_AGO, tap_x = 0, tap_y = 0, tap_level = 0;
  volatile int text_ticks = 0;
};

Calcio calcio_instance;

void CALCIO_init() { calcio_instance.BaseStart(); }
static constexpr size_t CALCIO_storageSize() { return sizeof(Calcio::Saved); }
static size_t CALCIO_save(void *storage) {
  const Calcio::Saved s = calcio_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t CALCIO_restore(const void *storage) {
  Calcio::Saved s;
  memcpy(&s, storage, sizeof(s));
  calcio_instance.Restore(s);
  return sizeof(s);
}
void CALCIO_isr() { calcio_instance.BaseController(); }
void CALCIO_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) calcio_instance.Resume();
}
void CALCIO_loop() {}
void CALCIO_menu() { calcio_instance.BaseView(); }
void CALCIO_screensaver() { calcio_instance.Screensaver(); }

void CALCIO_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_L) calcio_instance.ToggleMoving();
  if (event.control == OC::CONTROL_BUTTON_R) calcio_instance.RequestHit();
}
void CALCIO_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) calcio_instance.TurnLeft(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) calcio_instance.TurnRight(event.value);
}

#endif // ENABLE_APP_CALCIO
