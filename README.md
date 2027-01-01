# ISCO

Fifteen full-screen apps for the **Ornament & Crime** Eurorack module (Teensy 3.2).
Every app uses the whole display and all the jacks. What you see is what comes out.

ISCO is the *innermost stable circular orbit*: the last circle you can ride around a black hole before you fall in.
The first app is a ball running around a circle, so the name fits. The last app is Dadi, the dice, and ISCO is complete.

The on-screen words are in Italian: there is a small dictionary below.

![The fifteen apps of ISCO](images/isco.png)

## The apps

| App | What it is |
|---|---|
| **Orbita** | A circular LFO. A ball runs around a circle, and a wavefolder creases it. |
| **Quadriade** | An 8-step chord sequencer. *Quadriade* means four-note chord: root, third, fifth and seventh. |
| **Numeri** | Four big numbers, four trigger sequencers, 1 to 16 steps each. |
| **Pentacolo** | A generative four-voice sequencer drawn as a star. |
| **Nervo** | A plucked string. Four points of the same string become four CVs. |
| **Spigolo** | A stereo oscillator that draws polygons. It starts as a pure sine. |
| **Calcio** | A physically modelled kick drum with a groove. Move the ball, change the sound. |
| **Operatori** | An FM oscillator with two operators, the letters A and B. Bring them together and they mix. |
| **La Mosca** | A fly living inside the screen. Its flight and its steps become CVs and triggers, and you can hear it buzz. |
| **Vettore** | A vector oscillator. Four letters, four waves, and a ball with a moon that travels between them. |
| **Grani** | A granular delay. Sound goes in, and comes out in grains: normal, an octave up, an octave down and backwards. |
| **Nastro** | A tape machine. Record a few seconds, loop them, and play them very slowly, fast or backwards while the reels turn. It is also a tape delay. |
| **Colpo** | A physically modelled percussion instrument. Choose a material, choose what you hit it with, and hit it. The word on the screen bends like the sound. |
| **Vocali** | A singing voice: a man, a woman or a robot. The vowel fills the screen and shakes while it sings, and a second voice follows a fifth above. |
| **Dadi** | Two dice that mangle the sound. At every trigger they roll: one chooses what happens, the other how many pieces. A double falls into the reverb. |

**[Read the manual](MANUAL.md)**: how every app works, all the controls, and patches to start with.

## Install

**For Teensy 3.2 modules only** (o_C and µO_c). It does not run on Teensy 4.0 or 4.1.
It replaces the firmware you have now, so save your settings and keep a copy of your old firmware file first.

1. Download `isco-T32.hex` from the [firmware](firmware) folder.
2. Open it with [Teensy Loader](https://www.pjrc.com/teensy/loader.html).
3. Connect the module by USB. If its VUSB-VIN trace is cut, it needs rack power too. If the trace is **not** cut, never connect USB and rack power together.
4. Press the small button on the Teensy board.
5. Check the calibration before you play.

To pick an app, long-press the right encoder. In the app list, long-press the right encoder again to save.

ISCO does not include the Hemisphere app: leaving it out gives our own apps almost half of the memory.
If you had the first ISCO, with Hemisphere, set up your apps again after updating: the saved settings move to another place.

## What has been tested

- All fifteen apps are tested on a computer against a mock module (`./test.sh`).
- We use one real module, a µO_c with a Teensy 3.2. Operatori, La Mosca, Vettore, Grani, Nastro, Colpo and Vocali have been played on it.
- Dadi is the newest. It runs on our module, but it has spent little time there.
- Grani, Nastro and Dadi take audio into a jack made for control voltages, with a faster reading of the inputs that we wrote for it. On our module it sounds clean. Tell us how it sounds on yours.
- The separate CV inputs of Spigolo are newer: tested on the computer, **not yet on a module**.

This is a hobby project, with no warranty. Use it at your own risk.

## Controls

This is the short version. The [manual](MANUAL.md) explains everything.

Outputs swing within ±3 V unless noted. "Press" means pressing the encoder.

### Orbita
![Orbita](images/orbita.png)

| | |
|---|---|
| Left encoder | speed (press: ball back to the start) |
| Right encoder | fold |
| TR1 / TR2 | reset / clock, one turn per clock, multiplied or divided |
| CV1 / CV2 | speed (V/oct) / fold |
| A, B | horizontal and vertical position |
| C, D | the same two waves without the fold |

### Quadriade
![Quadriade](images/quadriade.png)

| | |
|---|---|
| Left encoder | step (press: the sequence ends here) |
| Right encoder | value (press: note or chord type) |
| TR1 / TR2 | next step / back to step 1 |
| A, B, C, D | root, third, fifth, seventh (1 V/oct, C1 = 0 V) |

### Numeri
![Numeri](images/numeri.png)

| | |
|---|---|
| Left encoder | which sequencer (press: the sequence ends here) |
| Right encoder | which step (press: add or remove the trigger) |
| Up button | clock of this sequencer: TR1 or its own input |
| TR1 | clock for all. B, C and D can use TR2, TR3 and TR4 instead |
| CV1 | a gate above 2 V resets all four |
| A, B, C, D | triggers |

### Pentacolo
![Pentacolo](images/pentacolo.png)

| | |
|---|---|
| Left encoder | parameter: Chaos, Blood, Forma |
| Right encoder | its value (press: new notes) |
| TR1 to TR4 | each trigger moves its own voice to the next point |
| CV1 / CV2 | a gate above 2 V resets / adds to Chaos |
| A, B, C, D | the four voices (1 V/oct, C1 = 0 V) |

**Chaos** is the chance that a note changes when it is played, **Blood** is the scale, **Forma** is the figure: the pentacle has 5 notes, the others 12.

### Nervo
![Nervo](images/nervo.png)

| | |
|---|---|
| Left encoder | parameter: Tensione, Freno, Punto |
| Right encoder | its value (press: pluck) |
| TR1 / TR2 | pluck / pluck from the other side, inverted |
| TR3 / TR4 | mute the string / pluck at a random point |
| CV1 / CV2 | adds to Tensione / adds to Punto |
| A, B, C, D | four points of the string |

### Spigolo
![Spigolo](images/spigolo.png)

| | |
|---|---|
| Left encoder | parameter: Angoli, Denti, Giro, Piega |
| Right encoder | its value (press: broken or continuous side) |
| Up / down buttons | octave |
| TR1 | sync |
| CV1 / CV2 / CV3 / CV4 | pitch (1 V/oct) / Angoli / Giro / Piega |
| A, B | the figure, in stereo |
| C, D | one octave below / clean sine |

**Angoli** goes from a circle to fewer and fewer corners, **Denti** tilts the sides, **Giro** rotates the figure and above 50 becomes timbre, **Piega** folds above zero and is a VCA below zero. The module runs at 16.7 kHz, so bright settings on high notes are rough.

### Calcio
![Calcio](images/calcio.png)

| | |
|---|---|
| Left encoder | parameter (press: move the ball with both encoders) |
| Right encoder | its value (press: hit) |
| TR1 / TR2 / TR3 | kick / hand that mutes the skin / kick at a random point |
| TR4 | sixteenth-note clock for the groove |
| CV1 / CV2 | pitch (1 V/oct) / adds to the selected parameter |
| A / B | kick only / skin only |
| C / D | groove only / envelope, 0 to 3 V |

**Tipo** goes from electronic to acoustic to organic. **Colpo 2, 3, 4** are the ghost hits between kicks, **Scia** turns them into a low rumble, and **Nota code** tunes them against the kick.

### Operatori
![Operatori](images/operatori.png)

| | |
|---|---|
| Left encoder | parameter: Vicino, Rapporto, Ritorno, Colpo (press: hit) |
| Right encoder | its value (press: clean exchange or tangle) |
| Up / down buttons | octave |
| TR1 / TR2 | hit / sync |
| CV1 / CV2 / CV3 / CV4 | pitch (1 V/oct) / Vicino / Rapporto / Ritorno |
| A, B | the two letters |
| C, D | both together / one octave below |

**Vicino** brings the letters together, which is the amount of FM. **Rapporto** is the frequency ratio of B to A, **Ritorno** is feedback, and **Colpo** throws the letters against each other at every trigger.

### La Mosca
![La Mosca](images/mosca.png)

| | |
|---|---|
| Left encoder | parameter: Taglia, Nervi, Volo, Sonno |
| Right encoder | its value (press: C gives triggers, or a gate while it flies) |
| Up / down buttons | scare it / make it land |
| TR1 / TR2 | scare it / make it land |
| CV1 / CV2 / CV3 / CV4 | Taglia (1 V/oct) / Nervi / Volo / Sonno |
| A, B | horizontal and vertical position |
| C | 0 to 5 V: a trigger at every turn, landing, take-off and step |
| D | the buzz |

**Taglia** goes from a gnat to a big fat fly, **Nervi** is how often it turns, **Volo** is how fast it flies, **Sonno** is how long it stays down.

### Vettore
![Vettore](images/vettore.png)

| | |
|---|---|
| Left encoder | parameter: Percorso, Tempo, Luna, Giri, Onda A, B, C, D (press: launch the ball) |
| Right encoder | its value |
| Up / down buttons | octave of the selected letter, or of all four on the other parameters |
| TR1 / TR2 | launch the ball / sync |
| CV1 / CV2 / CV3 / CV4 | pitch (1 V/oct) / ball to the right / ball up / faster |
| A / B | the sound / the same sound, arriving later |
| C, D | horizontal and vertical position of the moon |

**Percorso** is the path of the ball and **Tempo** is how long a lap takes. **Luna** is the distance of the moon, which is what you hear, and **Giri** is how many times it turns in each lap. **Onda** is the wave of each letter.

### Grani
![Grani](images/grani.png)

| | |
|---|---|
| Left encoder | Punto (press: freeze the sound) |
| Right encoder | Grana (press: switch to Nuvola and back) |
| TR1 / TR2 | one grain per output at every trigger / freeze while the gate is high |
| CV1 | **the sound goes in here** |
| CV2 / CV3 / CV4 | Punto / Grana / Nuvola |
| A / B | grains as they are / one octave up |
| C / D | one octave below / backwards |

**Punto** is how far back the grains are taken, up to about a second and a half. **Grana** is how long they are, from 10 to 500 ms. **Nuvola** is how many they are and how far they scatter.

### Nastro
![Nastro](images/nastro.png)

| | |
|---|---|
| Left encoder | Velocità (press: record, press again: close the loop and play. In Delay: freeze) |
| Right encoder | value of the parameter (press: next one) |
| Up / down buttons | stop and start the tape / backwards |
| TR1 / TR2 | back to the start of the loop / record while the gate is high. In Delay: clock / freeze |
| TR3 / TR4 | backwards / stop, while the gate is high |
| CV1 | **the sound goes in here** |
| CV2 / CV3 / CV4 | speed (1 V/oct) / Inizio / Lungo. In Delay: speed / Ripeti / Tempo |
| A, B | the sound, from two playback heads |
| C / D | a trigger at every loop or repeat / position in it, 0 to 5 V |

**Modo** chooses between *Loop* and *Delay*. **Velocità** is the speed, from 1/16 to 4 times, and below zero it plays backwards. **Wet/Dry** mixes the tape with the live sound: at 50 both are full. **Testine** chooses the heads.
In Loop, **Lungo** is how much tape is in the loop, **Inizio** is where it starts, and **Durata** is how much you record next time.
In Delay, **Tempo** is the time between repeats, **Ripeti** is how many you hear, and **Durata** is the longest time.

### Colpo
![Colpo](images/colpo.png)

| | |
|---|---|
| Left encoder | the material: steel, plastic, wood, glass (press: hit) |
| Right encoder | value of the parameter (press: next one) |
| TR1 / TR2 | hit / a hand that mutes it while the gate is high |
| CV1 / CV2 / CV3 / CV4 | pitch (1 V/oct) / Punto / Decay / the material, 3 V for each step |
| A, B | the sound, heard from two points |
| C / D | envelope, 0 to 5 V / a trigger at every hit, bounces too |

The big word is the material, the small one is the beater, and the arrow shows where it hits.
**Battente** is the beater: felt, rubber, wood or steel. **Nota** is the pitch, **Decay** goes from dry to very long, and **Punto** moves the hit from the centre to the edge. **Forma** chooses between a bar, a plate and a bell. With **Rimbalzo** the beater falls and bounces, faster and softer. **Forza** is how hard you hit.

### Vocali
![Vocali](images/vocali.png)

| | |
|---|---|
| Left encoder | the vowel (press: voice on or off, when it is continuous) |
| Right encoder | value of the parameter (press: next one) |
| Up / down buttons | continuous voice / the voice waits for triggers |
| TR1 / TR2 | sing, after the down button / a random vowel |
| CV1 / CV2 / CV3 / CV4 | pitch (1 V/oct) / the vowel, one every half volt / Breath / Pressed |
| A / B | the voice / a second voice, a fifth above |
| C / D | envelope, 0 to 5 V / a trigger at every new vowel |

The man sings in capital letters, the woman in handwriting, the robot in binary code.
**Breath** is how hard it blows, **Pressed** goes from breathy to tight, **Vibrato** and **Glide** are what they say, **Voice** chooses who sings, and **Decay** is how long the voice takes to fade after a trigger.

### Dadi
![Dadi](images/dadi.png)

| | |
|---|---|
| Left encoder | Chance (press: roll the dice) |
| Right encoder | Mix or Reverb (press: switch) |
| Up / down buttons | hold the left die / the right die |
| TR1 / TR2 | roll / roll a double |
| TR3 / TR4 | hold the left die / the right die, while the gate is high |
| CV1 | **the sound goes in here** |
| CV2 / CV3 / CV4 | left die / right die, 1 V for each number / Chance |
| A / B | the mangled sound / the clean sound |
| C / D | the sum of the dice, 0 to 5 V / a trigger at every piece |

The left die is the effect: **1** cuts and stutters, **2** repeats higher and higher, **3** rips it backwards, **4** crashes to a stop, **5** speeds up, **6** destroys. The right die is the number of pieces.
**Chance** is how often the dice hit: empty dice let the sound pass clean. **Mix** is how much you hear, and **Reverb** is how long the tail of a double lasts.

## Small dictionary

| Italian | English | | Italian | English |
|---|---|---|---|---|
| Numeri | numbers | | Calcio | kick |
| Spigolo | edge | | Nervo | nerve |
| Forma | shape | | Tipo | type |
| Tensione | tension | | Nota | note |
| Freno | damping | | Coda | tail |
| Punto | point | | Mazza | beater |
| Angoli | corners | | Colpo | hit |
| Denti | teeth | | Scia | trail |
| Giro | turn | | Pallino | ball |
| Piega | fold | | Vicino | close |
| Rapporto | ratio | | Ritorno | feedback |
| Nota code | note of the tails | | Colpi | hits |
| Scambio | exchange | | Intreccio | tangle |
| Mosca | fly | | Taglia | size |
| Nervi | nerves | | Volo | flight |
| Sonno | sleep | | C a scatti / in volo | C in triggers / while flying |
| Percorso | path | | Tempo | time |
| Luna | moon | | Giri | turns |
| Onda | wave | | Ottava | octave |
| Cerchio | circle | | Otto | figure eight |
| Lettere | letters | | Rimbalzo | bounce |
| A caso | random | | Triangolo | triangle |
| Sega | saw | | Quadra | square |
| Organo | organ | | Gola | throat |
| Vetro | glass | | Grani | grains |
| Grana | grain size | | Nuvola | cloud |
| Congela | freeze | | Sì / No | yes / no |
| Nastro | tape | | Velocità | speed |
| Lungo | long, the loop length | | Inizio | start |
| Durata | duration | | Testine | tape heads |
| Gira | it turns | | Fermo | stopped |
| Modo | mode | | Ripeti | repeat |
| Battente | beater | | Forza | strength |
| Vocali | vowels | | Dadi | dice |

## Build it yourself

You need git and [PlatformIO](https://platformio.org).

```bash
./build.sh
```

The script downloads the exact Phazerville version we use, adds the apps and compiles.

Some folders also have a `prototipo.html`: open it in a browser to try the app without a module.

## Credits and licence

ISCO is an unofficial project, built on [Phazerville](https://github.com/djphazer/O_C-Phazerville) by djphazer and contributors (branch T32), which continues [Hemisphere Suite](https://github.com/Chysn/O_C-HemisphereSuite) by Jason Justian and the original [Ornament & Crime](https://ornament-and-cri.me) by Patrick Dowling, mxmxmx and Tim Churches. Without their work this would not exist.

The voice of **Vocali** comes from [Chimera](https://github.com/jamesondh/chimera-vocal-synth) by Jameson Hodge: the anatomy, the measures of the vowels and the idea. Chimera is released under the MIT licence, and its text is in [Vocali/LICENZA-CHIMERA.txt](Vocali/LICENZA-CHIMERA.txt). Play the original at [chimera.audio](https://www.chimera.audio/). Thank you Jameson!

Ideas and testing on the module by fiocz. Code written with Claude.

Released under the [GNU GPL v3](LICENSE). The code we build on keeps its own licences and authors.
