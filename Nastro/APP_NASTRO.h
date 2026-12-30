// Nastro: registratore a nastro, app a tutto schermo per O_C Phazerville (T32)
//
//   Sullo schermo ci sono solo le due bobine, che girano come gira il nastro. Due modi:
//   LOOP: registra qualche secondo di quello che entra in CV1 e lo suona in tondo: lentissimo,
//   veloce, al contrario. A nastro fermo o vuoto passa il suono dal vivo.
//     Lungo   = quanto nastro gira in tondo
//     Inizio  = da dove comincia
//     Durata  = quanto registra la prossima volta: 1,5 secondi nitidi, 3 scuri, 6 molto scuri
//     Testine = A+B: da A la prima, da B la seconda, mezzo giro piu' in la'.
//               A oppure B: quella sola da tutte e due le uscite
//   DELAY: eco a nastro. Il nastro incide sempre e le testine lo rileggono in ritardo.
//     Tempo   = distanza tra le ripetizioni; col clock in TR1 e' una divisione del clock
//     Ripeti  = quante se ne sentono; verso il massimo l'eco si gonfia e non finisce piu'
//     Durata  = l'eco piu' lungo: 0,7, 1,5 o 2,9 secondi
//     Testine = A+B: B legge a meta' strada, l'eco rimbalza. A oppure B: quella sola
//   Velocita' = da 1/16 a 4 volte; sotto lo zero va al contrario
//   Wet/Dry   = 100 solo nastro, 50 nastro e suono dal vivo tutti e due pieni, 0 solo dal vivo
//   CV1 = il suono   CV2 = velocita', 1 V per ottava
//   CV3 = Inizio o Ripeti   CV4 = Lungo o Tempo   (6 V = tutto)
//   TR1 = torna all'inizio, o clock dell'eco
//   TR2 = registra, o congela l'eco, finche' il gate e' alto
//   TR3 = al contrario, TR4 = ferma il nastro, finche' il gate e' alto
//   A, B = il suono   C = un trigger a ogni giro   D = a che punto e' il giro, da 0 a 5 V
//   Encoder sinistro = Velocita'   (premi: registra e chiude il giro, o congela e scioglie l'eco)
//   Encoder destro   = i parametri, poi Wet/Dry e Modo   (premi: passa al prossimo)
//   Pulsante su = ferma e riparte   Pulsante giu' = al contrario
//   Il pallino lampeggia mentre registra; nel Delay batte a ogni ripetizione, fisso se congelato.
//   Le scritte si vedono solo quando tocchi un comando.
//
// La memoria del suono e' la stessa di Grani: aprire Grani cancella il nastro.
// Serve la lettura veloce degli ingressi (KeepFast e fast_value in OC_ADC, vedi isco.patch).
// Per attivarla: -DENABLE_APP_NASTRO in platformio.ini e in OC_apps.cpp
//   #include "APP_NASTRO.h"
//   DECLARE_APP('N','S', "Nastro", NASTRO),

#ifdef ENABLE_APP_NASTRO

#include "HSApplication.h"
#include "OC_ADC.h"
#include "APP_SUONO.h"

class Nastro : public HSApplication {
public:
  // I primi sei sono quelli dell'encoder destro; nel Delay alcuni hanno un valore loro
  enum { LUNGO, INIZIO, DURATA, TESTINE, WET, MODO, PARAMETERS, TEMPO = PARAMETERS, RIPETI, WET_DELAY, RATIO, VALUES };

  struct Saved {
    int8_t gear;
    uint8_t options;       // durata, testine, modo e parametro scelto
    uint8_t value[7];      // lungo, inizio, wet, tempo, ripeti, wet del delay, divisione
  };

  void Start() {}
  void Resume() {
    if (Suono::Take('N')) { // prima c'era un'altra app: il nastro non c'e' piu'
      cells = 0;
      recording = false;
      filled = 0;
    }
  }

  void Controller() {
    if (text_ticks > 0) --text_ticks;
    ++ticks;
    OC::ADC::KeepFast();

    // 3 V = 32768. Il filo di tensione continua si toglie, senno' ogni giunta farebbe un tonfo
    const int in = OC::ADC::fast_value(ADC_CHANNEL(0)) * 5 / 3;
    still += ((in * 256) - still) >> 8;

    for (int i = 0; i < 3; ++i) smooth[i] += (In(i + 1) * 256 - smooth[i]) >> 6; // circa 4 ms
    pitch = Factor(smooth[0] >> 8);
    const bool delay = value[MODO];
    Follow(start, Wanted(INIZIO, smooth[1] >> 8));
    Follow(length, Wanted(LUNGO, smooth[2] >> 8));
    Follow(back, Wanted(RIPETI, smooth[1] >> 8));
    Follow(time, Wanted(TEMPO, smooth[2] >> 8));
    // Col clock CV4 sposta la divisione, e la cambia solo se e' un movimento vero
    const int spot = value[RATIO] * 256 + (smooth[2] >> 8) * 2 / 9;
    if (abs(spot - ratio * 256) > 154) ratio = constrain((spot + 128) >> 8, 0, RATIOS - 1);

    const bool gate = Gate(1);
    if (gate != gate_before) {
      if (delay) hold = gate;
      else request = gate ? RECORD : PLAY;
    }
    gate_before = gate;
    const int wish = request;
    request = NOTHING;
    if (wish == RECORD && !delay) Record();
    if (wish == PLAY && recording) Finish();

    const int speed = Speed(gear);
    Tick(in - (still >> 8), running && !Gate(3) ? (Gate(2) ? -speed : speed) : 0, Clock(0));
  }

  // in: 32768 = 3 V. target: velocita' del motore, 65536 = quella normale
  void Tick(int in, int target, bool restart) {
    if (delaying != bool(value[MODO])) {
      delaying = value[MODO];
      Clean();
    }
    if (delaying) {
      Delay(in, target, restart);
      return;
    }
    if (recording) {
      travel += 65536;
      sum += in;
      if (++summed == 1 << grade) {
        suono_cells[cells] = Suono::Encode(sum >> grade);
        sum = summed = 0;
        ++cells;
      }
      Hush();
      Output(in, 65536);
      Out(3, cells * FIVE / SUONO_CELLS);
      if (cells == SUONO_CELLS) Finish();
      return;
    }
    if (cells < 8) {
      Hush();
      Output(in, 65536);
      Out(3, 0);
      return;
    }

    const int L = loop, z = first;
    Region();
    const bool resized = L != loop;
    bool jump = resized || z != first;
    if (jump) place = Wrap(place);

    const int v = Motor(target), step = v >> grade;
    place += step;
    if (restart || rewind) {
      place = v < 0 ? (loop - 1) << 16 : 0;
      jump = true;
      ClockOut(2);
    } else if (place < 0 || place >= loop << 16) {
      place = Wrap(place);
      jump = true;
      ClockOut(2);
    }
    rewind = false;

    const int loud = min(abs(v) * 10, 32768); // nastro fermo = silenzio
    for (int j = 0; j < 2; ++j) {
      const int p = j ? Wrap(int64_t(place) + (loop << 15)) : place;
      const int y = Read(p, step) * loud >> 15;
      // Niente schiocchi dove il nastro e' giuntato: il salto si scioglie in pochi millesimi
      if ((jump && !j) || abs(p - before[j]) > abs(step) + 655) bump[j] = (last[j] - y) * 256;
      before[j] = p;
      Heal(j, y);
    }
    Output(in, target ? 0 : (32768 - loud) * 2); // a nastro fermo si sente il suono dal vivo
    Out(3, int((int64_t(place) * FIVE / loop) >> 16));
  }

  // L'eco: il nastro incide sempre e le testine rileggono l'ultimo pezzo. A legge a T, B a meta' strada.
  // Ogni testina gira dentro il suo pezzo alla velocita' scelta; finito il tempo passa a quello dopo
  void Delay(int in, int target, bool clock) {
    if (grade != value[DURATA]) Clean();
    if (since < 1 << 30) ++since;
    if (clock) {
      beat = since < 4 * SECOND ? since : 0;
      since = 0;
    } else if (since > 4 * SECOND) {
      beat = 0;
    }
    const int one = 65536 >> grade; // un campione, in celle x 65536
    const int gap = Gap() - echo;   // cambiando tempo la nota scivola
    if (abs(gap) < 1700) echo += gap;
    else echo += constrain(int(int64_t(gap) * 39 >> 16), -one * 3 / 5, one * 3 / 5);

    const int v = Motor(target), step = v >> grade;
    const int loud = min(abs(v) * 10, 32768);
    const int now = summed << 16 >> grade; // dove si sta incidendo, dopo l'ultima cella intera
    for (int j = 0; j < 2; ++j) {
      Head &h = head[j];
      const int L = echo >> j;
      h.age += one;
      h.at += step;
      if (h.age >= L) {
        h.age -= L;
        h.gone = hold ? 0 : h.age;
        h.at = int64_t(h.age) * v >> 16;
        if (v < 0) h.at += L;
        if (!j) ClockOut(2);
      } else if (h.at < 0 || h.at >= L) {
        h.at %= L;
        if (h.at < 0) h.at += L;
      }
      const int far = h.gone + L - h.at; // quanto indietro
      const int m = max(1, (abs(step) + 65535) >> 16);
      int y = 0;
      for (int i = 0; i < m; ++i) y += Past(now - far + i * step / m);
      y = (y / m) * loud >> 15;
      if (abs((held ? 0 : one) - (far - before[j])) > abs(step) + one + 655) bump[j] = (last[j] - y) * 256;
      before[j] = far;
      Heal(j, y);
    }
    if (held && !hold) seam = true;
    held = hold;

    // Ogni ripetizione e' un po' piu' scura, e senza tensione continua
    const int y = last[value[TESTINE] == 2 ? 1 : 0];
    dark += (y * 64 - dark) * 77 / 128;
    flat += (dark - flat) >> 9;
    if (!held) {
      sum += in + int(int64_t((dark - flat) >> 6) * back * 471 / 409 >> 15);
      if (++summed == 1 << grade) {
        // Il pezzo nuovo si attacca morbido a quello vecchio, senno' l'eco ripete il colpo
        const int raw = sum >> grade;
        if (seam) ink = (wrote - raw) * 256;
        seam = false;
        ink -= ink / 64;
        wrote = raw + ink / 256;
        suono_cells[front] = Suono::Encode(wrote);
        sum = summed = 0;
        if (++front == SUONO_CELLS) front = 0;
        if (filled < SUONO_CELLS) ++filled;
      }
      head[0].gone += one;
      head[1].gone += one;
    }
    Output(in, 0);
    Out(3, int(int64_t(head[0].age) * FIVE / echo));
  }

  void View() {
    DrawFigure();
    if (text_ticks > 0) DrawText();
  }
  void DrawFigure() {
    const uint32_t now = travel;
    // Radianti: 57 pixel di nastro al secondo, divisi per il raggio di quello avvolto
    const float gone = int32_t(now - seen) * (57.0f / 65536.0f / SECOND);
    seen = now;
    // Nel Delay piu' l'eco e' lungo, piu' nastro sta a destra
    const int at = delaying ? echo >> 15 : recording ? int(cells) : cells < 8 ? 0 : first + (place >> 16);
    wound += (float(at) / SUONO_CELLS - wound) * 0.2f; // quando il giro ricomincia le bobine si riassestano
    angle[0] = Turn(angle[0] + gone / Radius(1 - wound));
    angle[1] = Turn(angle[1] + gone / Radius(wound));
    DrawReel(32, 1 - wound, angle[0]);
    DrawReel(96, wound, angle[1]);
    if (delaying ? hold || head[0].age < echo / 4 : recording && ticks % (SECOND * 4 / 5) < uint32_t(SECOND / 2)) {
      gfxRect(63, 54, 3, 7);
      gfxRect(62, 55, 5, 5);
      gfxRect(61, 56, 7, 3);
    }
  }

  void TurnSpeed(int direction) {
    gear = constrain(gear + direction, -GEARS, GEARS);
    Show(TEXT_SPEED);
  }
  void Reverse() {
    gear = -gear;
    Show(TEXT_SPEED);
  }
  void TurnValue(int direction) {
    const int slot = Slot();
    const int most = slot == RATIO ? RATIOS - 1 : slot == MODO ? 1 : slot == DURATA || slot == TESTINE ? 2 : 100;
    const int by = most == 100 ? direction * 4 : direction > 0 ? 1 : -1;
    const int v = constrain(value[slot] + by, 0, most);
    if (slot == MODO && v != value[MODO]) { // si riparte col nastro vuoto
      hold = false;
      running = true;
    }
    value[slot] = v;
    Show(TEXT_VALUE);
  }
  void NextParameter() {
    parameter = (parameter + 1) % PARAMETERS;
    Show(TEXT_VALUE);
  }
  void PressRecord() {
    if (value[MODO]) {
      hold = !hold;
      running = true;
    } else {
      request = recording ? PLAY : RECORD;
    }
    text_ticks = 0; // basta il pallino
  }
  void PressStop() {
    running = !running;
    Show(TEXT_MOTOR);
  }

  Saved Save() const {
    Saved s;
    s.gear = gear;
    s.options = value[DURATA] | value[TESTINE] << 2 | value[MODO] << 4 | parameter << 5;
    for (int i = 0; i < 7; ++i) s.value[i] = value[Kept(i)];
    return s;
  }
  void Restore(const Saved &s) {
    gear = constrain(int(s.gear), -GEARS, GEARS);
    value[DURATA] = min(s.options & 3, 2);
    value[TESTINE] = min(s.options >> 2 & 3, 2);
    value[MODO] = s.options >> 4 & 1;
    parameter = min(s.options >> 5, PARAMETERS - 1);
    for (int i = 0; i < 7; ++i) value[Kept(i)] = min(int(s.value[i]), Kept(i) == RATIO ? RATIOS - 1 : 100);
  }

private:
  static constexpr int FULL = 32768;    // corsa intera di un parametro
  static constexpr int SECOND = 16667;
  static constexpr int GEARS = 12;
  static constexpr int RATIOS = 8;
  static constexpr int LONGEST = SUONO_CELLS / 2 - 16; // l'eco piu' lungo, in celle
  static constexpr int FIVE = 7680;     // 5 V
  static constexpr int TEXT_TIME = SECOND * 5 / 2;
  enum Text { TEXT_SPEED, TEXT_VALUE, TEXT_MOTOR };
  enum Request { NOTHING, RECORD, PLAY };

  // Una testina del Delay, in celle x 65536: da quanto legge questo pezzo, dove, e quanto nastro e' passato
  struct Head {
    int age, at, gone;
  };

  static int Kept(int i) {
    static constexpr uint8_t kKept[7] = {LUNGO, INIZIO, WET, TEMPO, RIPETI, WET_DELAY, RATIO};
    return kKept[i];
  }
  // Quale valore muove l'encoder destro
  int Slot() const {
    if (!value[MODO]) return parameter;
    if (parameter == LUNGO) return beat ? RATIO : TEMPO;
    return parameter == INIZIO ? RIPETI : parameter == WET ? WET_DELAY : parameter;
  }

  // ---- Il nastro

  // Il motore ci mette un attimo a cambiare velocita'
  int Motor(int target) {
    const int away = target * 1024 - motor;
    if (abs(away) < 4027) motor = target * 1024;
    else motor += int64_t(away) * 39 >> 16;
    const int v = constrain(int64_t(motor >> 10) * pitch >> 16, -8 * 65536, 8 * 65536);
    travel += v;
    return v;
  }

  // Nastro vuoto e tutto da capo, quando cambia il modo o la durata dell'eco
  void Clean() {
    cells = 0;
    recording = false;
    grade = value[DURATA];
    sum = summed = 0;
    front = filled = 0;
    dark = flat = 0;
    wrote = 0;
    seam = true;
    since = 1 << 30;
    beat = 0;
    motor = Speed(gear) * 1024;
    echo = Gap();
    for (int j = 0; j < 2; ++j) {
      head[j].age = head[j].at = head[j].gone = 0;
      bump[j] = last[j] * 256;
      before[j] = -0x40000000;
    }
  }
  // Il tempo dell'eco che si vuole, in celle x 65536
  int Gap() const {
    static constexpr uint8_t kRatio[RATIOS] = {3, 4, 6, 8, 9, 12, 18, 24}; // dodicesimi: da 1/4 a 2
    int64_t t;
    if (beat) {
      t = ((int64_t(beat) * kRatio[ratio] << 16) / 12) >> grade;
      while (t > int64_t(LONGEST) << 16) t /= 2;
    } else {
      t = int64_t(uint32_t(time) * uint32_t(time) >> 15) * LONGEST * 2;
    }
    return constrain(t, int64_t(SECOND / 100 << 16 >> grade), int64_t(LONGEST) << 16);
  }
  // Il suono a p celle dal punto dove si incide, p sotto zero
  int Cut(int i) const {
    i = constrain(i, -SUONO_CELLS + 4, -1);
    if (-i > filled) return 0;
    i += front;
    return Suono::Decode(suono_cells[i < 0 ? i + SUONO_CELLS : i]);
  }
  int Past(int p) const {
    const int i = p >> 16;
    return Curve(Cut(i - 1), Cut(i), Cut(i + 1), Cut(i + 2), p >> 5 & 2047);
  }

  void Record() {
    recording = true;
    cells = 0;
    grade = value[DURATA];
    sum = summed = 0;
    for (int j = 0; j < 2; ++j) bump[j] = last[j] * 256;
  }
  // Fine della registrazione: parte subito in tondo, alla velocita' scelta
  void Finish() {
    recording = false;
    running = true;
    motor = Speed(gear) * 1024;
    place = 0;
    first = 0;
    loop = 1;
    rewind = true;
    before[0] = before[1] = -0x40000000;
  }

  static int Speed(int g) {
    static constexpr int kSpeed[GEARS + 1] = {0,     4096,  8192,  16384,  21845,  32768, 43691,
                                              49152, 65536, 98304, 131072, 196608, 262144};
    return g < 0 ? -kSpeed[-g] : kSpeed[g];
  }
  // Volt per ottava: 1536 = il doppio. 65536 = fermo dov'e'
  static int Factor(int cv) {
    if (abs(cv) < 16) return 65536;
    const int x = constrain(cv, -6 * 1536, 6 * 1536) + 8 * 1536;
    const int part = x % 1536, i = part / 24;
    const int up = Suono::kPower[i] + int(Suono::kPower[i + 1] - Suono::kPower[i]) * (part % 24) / 24;
    return int64_t(up) * 2 << (x / 1536) >> 8;
  }
  int Wanted(int i, int cv) const { return constrain((value[i] * FULL + 50) / 100 + cv * 32 / 9, 0, FULL); }
  // Segue solo i movimenti veri: il fruscio di un ingresso non deve spostare le giunte
  static void Follow(int &now, int wanted) {
    if (abs(now - wanted) > 128) now = wanted;
  }

  void Region() {
    const int shortest = min(int(cells), (SECOND / 50 >> grade) + 1); // un cinquantesimo di secondo
    loop = max(shortest, (int(cells) * int(uint32_t(length) * uint32_t(length) >> 15) + FULL / 2) >> 15);
    first = int64_t(start) * (cells - loop) >> 15;
  }
  int Wrap(int64_t p) const {
    const int all = loop << 16;
    if (p >= 0 && p < all) return p;
    if (p >= all && p < 2 * int64_t(all)) return p - all;
    p %= all;
    return p < 0 ? p + all : p;
  }

  int Cell(int i) const { return Suono::Decode(suono_cells[first + constrain(i, 0, loop - 1)]); }
  // Tra una cella e l'altra passa una curva
  static int Curve(int a, int b, int c, int d, int f) {
    int t = (3 * (b - c) + d - a) * f >> 11;
    t = (2 * a - 5 * b + 4 * c - d + t) * f >> 11;
    return b + ((c - a + t) * f >> 12);
  }
  int Point(int p) const {
    const int i = p >> 16;
    return Curve(Cell(i - 1), Cell(i), Cell(i + 1), Cell(i + 2), p >> 5 & 2047);
  }
  // Ad alta velocita' fa la media di quello che salta, senno' fischia
  int Read(int p, int step) const {
    const int m = (abs(step) + 65535) >> 16;
    if (m <= 1) return Point(p);
    int y = 0;
    for (int j = 0; j < m; ++j) y += Point(p + j * step / m);
    return y / m;
  }
  void Heal(int j, int y) {
    bump[j] = int64_t(bump[j]) * 64553 / 65536;
    last[j] = y + bump[j] / 256;
  }
  // Le testine tacciono, senza schiocco
  void Hush() {
    Heal(0, 0);
    Heal(1, 0);
  }
  static void Slide(int &now, int wanted) {
    now += (wanted - now) / 100;
    if (abs(wanted - now) < 100) now = wanted;
  }
  // Quale testina esce da A e da B, e il suono dal vivo insieme. A meta' di Wet/Dry sono tutti e due
  // pieni. open = quanto dal vivo passa comunque. Le punte si arrotondano
  void Output(int in, int open) {
    const int heads = value[TESTINE], w = value[value[MODO] ? WET_DELAY : WET];
    Slide(wet, min(65536, w * 131072 / 100));
    Slide(dry, max(open, min(65536, (100 - w) * 131072 / 100)));
    Slide(mix[0], heads == 2 ? 0 : 65536);
    Slide(mix[1], heads == 1 ? 65536 : 0);
    const int live = int64_t(constrain(in, -32767, 32767)) * dry >> 16;
    const int room = int64_t(dry) * 9830 >> 16, knee = 32767 - room;
    for (int j = 0; j < 2; ++j) {
      const int tape = (int64_t(last[0]) * mix[j] + int64_t(last[1]) * (65536 - mix[j])) >> 16;
      const int y = int(int64_t(tape) * wet >> 16) + live, over = abs(y) - knee;
      int size = abs(y);
      if (over > 0) size = room ? knee + int(int64_t(room) * over / (room + over)) : 32767;
      Out(j, (y < 0 ? -size : size) * HSAPPLICATION_3V / 32767);
    }
  }

  // ---- Lo schermo

  static float Turn(float a) {
    while (a >= 6.2831853f) a -= 6.2831853f;
    while (a < 0) a += 6.2831853f;
    return a;
  }
  // Raggio del nastro avvolto: l'area cresce con la lunghezza, come dal vero
  static float Radius(float part) { return sqrtf(121 + constrain(part, 0.0f, 1.0f) * 555); }

  // Una bobina da studio: flangia chiara, mozzo nero e tre finestre che si allargano verso il bordo.
  // Dove dietro c'e' il nastro la finestra e' nera, dove manca e' chiara col contorno
  static void DrawReel(int cx, float part, float a) {
    static constexpr int cy = 31, ONE = 4096;
    const float r = Radius(part);
    const int pack = int(r * r + 0.999f); // dentro = distanza al quadrato minore di cosi'
    int rim = 30, hub = 9;
    for (int up = 0; up <= 30; ++up) {
      const int yy = up * up;
      while (rim * rim + yy > 924) --rim;
      while (hub >= 0 && hub * hub + yy > 92) --hub;
      for (int side = up ? -1 : 1; side <= 1; side += 2) {
        gfxRect(cx - rim, cy + up * side, 2 * rim + 1, 1);
        if (hub >= 0) graphics.clearRect(cx - hub, cy + up * side, 2 * hub + 1, 1);
      }
    }
    gfxRect(cx - 1, cy - 2, 3, 5);
    gfxRect(cx - 2, cy - 1, 5, 3);
    for (int i = 0; i < 3; ++i) {
      // Un incastro nel mozzo e un forellino fuori
      int c = lroundf(cosf(a + i * 2.0944f) * ONE), s = lroundf(sinf(a + i * 2.0944f) * ONE);
      for (int y = -13; y <= 13; ++y) {
        for (int x = -13; x <= 13; ++x) {
          const int rr = x * x + y * y;
          if (rr < 13 || (rr > 57 && rr < 122) || rr > 168) continue;
          if (x * c + y * s <= 0) continue;
          const int off = abs(x * s - y * c);
          if (rr <= 57) {
            if (off < 3277) gfxPixel(cx + x, cy + y);
          } else if (off < ONE) {
            graphics.clearRect(cx + x, cy + y, 1, 1);
          }
        }
      }
      // Una finestra. u = lontano dal centro, off = lontano dall'asse
      c = lroundf(cosf(a + 1.0472f + i * 2.0944f) * ONE);
      s = lroundf(sinf(a + 1.0472f + i * 2.0944f) * ONE);
      int left = 30, right = -30, top = 30, bottom = -30;
      for (int k = 0; k < 4; ++k) {
        const int u = k & 1 ? 26 : 13, w = (k & 1 ? 9 : 4) * (k & 2 ? 1 : -1);
        const int x = (u * c - w * s) / ONE, y = (u * s + w * c) / ONE;
        left = min(left, x - 1);
        right = max(right, x + 1);
        top = min(top, y - 1);
        bottom = max(bottom, y + 1);
      }
      for (int y = top; y <= bottom; ++y) {
        for (int x = left; x <= right; ++x) {
          const int u = x * c + y * s, rr = x * x + y * y;
          if (u <= 27 * ONE / 2 || rr > 650) continue;
          const int half = 13107 + (u - 27 * ONE / 2) * 43 / 102, off = abs(x * s - y * c);
          if (off >= half) continue;
          if (rr >= pack && u > 29 * ONE / 2 && rr <= 600 && off < half - 4301) continue;
          graphics.clearRect(cx + x, cy + y, 1, 1);
        }
      }
    }
  }

  void Show(Text what) {
    text = what;
    text_ticks = TEXT_TIME;
  }
  void DrawText() const {
    static constexpr const char *kSpeedName[GEARS + 1] = {"0",   "1/16", "1/8", "1/4", "1/3", "1/2", "2/3",
                                                          "3/4", "1",    "3/2", "2",   "3",   "4"};
    static constexpr const char *kName[VALUES] = {"LUNGO", "INIZIO", "DURATA",  "TESTINE", "WET/DRY",
                                                    "MODO",  "TEMPO",  "RIPETI", "WET/DRY", "TEMPO"};
    static constexpr const char *kRatioName[RATIOS] = {"1/4", "1/3", "1/2", "2/3", "3/4", "1", "3/2", "2"};
    static constexpr const char *kHeads[3] = {"A+B", "A", "B"};
    char word[12] = "";
    const int slot = Slot();
    const char *title = kName[slot];
    if (text == TEXT_SPEED) {
      title = "VELOCITA";
      strcpy(word, gear < 0 ? "-" : "");
      strcat(word, kSpeedName[abs(gear)]);
    } else if (text == TEXT_MOTOR) {
      title = "NASTRO";
      strcpy(word, running ? "GIRA" : "FERMO");
    } else if (slot == TESTINE) {
      strcpy(word, kHeads[value[TESTINE]]);
    } else if (slot == MODO) {
      strcpy(word, value[MODO] ? "DELAY" : "LOOP");
    } else if (slot == RATIO) {
      strcpy(word, kRatioName[value[RATIO]]);
    } else if (slot == DURATA) {
      WriteTime(word, SUONO_CELLS << value[DURATA] >> value[MODO]);
    } else if (slot == LUNGO) {
      const int all = cells ? int(cells) << grade : SUONO_CELLS << value[DURATA];
      WriteTime(word, max(SECOND / 50, int(int64_t(all) * value[LUNGO] * value[LUNGO] / 10000)));
    } else if (slot == TEMPO) {
      const int all = SUONO_CELLS / 2 << value[DURATA];
      WriteTime(word, max(SECOND / 100, int(int64_t(all) * value[TEMPO] * value[TEMPO] / 10000)));
    } else {
      WriteNumber(word, value[slot]);
    }
    Print(title, 2);
    const int left = Print(word, 10);
    gfxInvert(left - 1, 9, strlen(word) * 4 + 1, 7);
  }
  static char *WriteNumber(char *word, int n) {
    if (n >= 100) *word++ = '0' + n / 100;
    if (n >= 10) *word++ = '0' + n / 10 % 10;
    *word++ = '0' + n % 10;
    *word = 0;
    return word;
  }
  static void WriteTime(char *word, int samples) {
    const int ms = (int64_t(samples) * 1000 + SECOND / 2) / SECOND;
    if (ms < 1000) {
      strcpy(WriteNumber(word, ms), " MS");
    } else {
      word = WriteNumber(word, (ms + 50) / 1000);
      *word++ = '.';
      strcpy(WriteNumber(word, (ms + 50) / 100 % 10), " S");
    }
  }
  // Caratteri 3x5, piu' piccoli di quelli del modulo, al centro
  static int Print(const char *s, int y) {
    static constexpr char kLetters[] = "+-./0123456789ABCDEFGILMNOPRSTUVWYZ";
    static constexpr uint16_t kGlyph[] = {
        0x05D0, 0x01C0, 0x0002, 0x12A4, 0x7B6F, 0x2C97, 0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39AA,
        0x7252, 0x7BEF, 0x7BCE, 0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x7497,
        0x4927, 0x5FED, 0x6B6D, 0x2B6A, 0x6BA4, 0x6BAD, 0x388E, 0x7492, 0x5B6F, 0x5B6A, 0x5BFD, 0x5A92, 0x72A7};
    const int size = strlen(s), left = 65 - 2 * size;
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

  int value[VALUES] = {100, 0, 1, 0, 100, 0, 52, 45, 50, 5};
  int parameter = LUNGO;
  volatile int gear = 8; // velocita' 1
  volatile bool running = true;
  volatile int request = NOTHING;
  bool gate_before = false;

  volatile int cells = 0; // quante celle incise
  volatile bool recording = false;
  int grade = 1;          // una cella dura 1, 2 o 4 campioni: 2 alla `grade`
  int sum = 0, summed = 0;

  volatile int first = 0, place = 0; // dove comincia il giro, e la testina nel giro (x 65536)
  int loop = 1;
  int motor = 0;                     // velocita' x 65536 x 1024
  int pitch = 65536;
  int length = FULL, start = 0;
  int smooth[3] = {0, 0, 0};
  int still = 0;
  bool rewind = false;
  int before[2] = {0, 0}, bump[2] = {0, 0}, last[2] = {0, 0}, mix[2] = {65536, 0};
  int wet = 65536, dry = 0;

  bool delaying = false;
  volatile bool hold = false; // eco congelato
  bool held = false;
  int front = 0, filled = 0;  // prossima cella da incidere, e quante ne valgono
  volatile int echo = 65536;  // tempo dell'eco adesso, in celle x 65536
  Head head[2] = {{0, 0, 0}, {0, 0, 0}};
  int time = 0, back = 0, ratio = 5;
  volatile int beat = 0;      // campioni tra due clock, 0 = niente clock
  int since = 1 << 30;
  int dark = 0, flat = 0;
  int wrote = 0, ink = 0;
  bool seam = true;

  volatile uint32_t travel = 0; // nastro passato, 65536 a campione
  volatile uint32_t ticks = 0;
  uint32_t seen = 0;
  float wound = 0, angle[2] = {0, 1};

  volatile int text = TEXT_SPEED;
  volatile int text_ticks = 0;
};

Nastro nastro_instance;

void NASTRO_init() { nastro_instance.BaseStart(); }
static constexpr size_t NASTRO_storageSize() { return sizeof(Nastro::Saved); }
static size_t NASTRO_save(void *storage) {
  const Nastro::Saved s = nastro_instance.Save();
  memcpy(storage, &s, sizeof(s));
  return sizeof(s);
}
static size_t NASTRO_restore(const void *storage) {
  Nastro::Saved s;
  memcpy(&s, storage, sizeof(s));
  nastro_instance.Restore(s);
  return sizeof(s);
}
void NASTRO_isr() { nastro_instance.BaseController(); }
void NASTRO_handleAppEvent(OC::AppEvent event) {
  if (event == OC::APP_EVENT_RESUME) nastro_instance.Resume();
}
void NASTRO_loop() {}
void NASTRO_menu() { nastro_instance.BaseView(); }
void NASTRO_screensaver() { nastro_instance.DrawFigure(); }

void NASTRO_handleButtonEvent(const UI::Event &event) {
  if (event.type != UI::EVENT_BUTTON_PRESS) return;
  if (event.control == OC::CONTROL_BUTTON_L) nastro_instance.PressRecord();
  if (event.control == OC::CONTROL_BUTTON_R) nastro_instance.NextParameter();
  if (event.control == OC::CONTROL_BUTTON_UP) nastro_instance.PressStop();
  if (event.control == OC::CONTROL_BUTTON_DOWN) nastro_instance.Reverse();
}
void NASTRO_handleEncoderEvent(const UI::Event &event) {
  if (event.control == OC::CONTROL_ENCODER_L) nastro_instance.TurnSpeed(event.value);
  if (event.control == OC::CONTROL_ENCODER_R) nastro_instance.TurnValue(event.value);
}

#endif // ENABLE_APP_NASTRO
