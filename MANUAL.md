# ISCO manual

How each app works, what every control does, and a few patches to start with.
For installation and build instructions, see the [README](README.md).

- [Things all the apps share](#things-all-the-apps-share)
- [Orbita](#orbita): circular LFO
- [Quadriade](#quadriade): chord sequencer
- [Numeri](#numeri): trigger sequencer
- [Pentacolo](#pentacolo): generative sequencer
- [Nervo](#nervo): plucked string
- [Spigolo](#spigolo): polygon oscillator
- [Calcio](#calcio): kick drum
- [Operatori](#operatori): FM oscillator
- [La Mosca](#la-mosca): a fly
- [Vettore](#vettore): vector oscillator
- [Grani](#grani): granular delay
- [Nastro](#nastro): tape machine and tape delay
- [Colpo](#colpo): struck steel, plastic, wood and glass
- [Vocali](#vocali): a singing voice
- [Dadi](#dadi): dice that mangle the sound

## Things all the apps share

**Open an app.** Long-press the right encoder to see the app list. Turn it to choose, press it to open.

**Save your settings.** Long-press the right encoder on an app in the list. All the settings are saved, sequences included.

**Turn and press.** In this manual, *press* means a short press on the encoder. *Up* and *down* are the two small buttons.

**CV adds to the knob.** A CV is added to the value you set by hand. 6 V covers the whole range, and a negative voltage goes backwards. Anything under about 50 mV is ignored, so an empty jack changes nothing.

**Pitch.** Pitch inputs and outputs follow 1 V per octave.

**Quiet screens.** In Pentacolo, Nervo, Spigolo, Calcio, Operatori, La Mosca, Vettore, Grani, Nastro, Colpo, Vocali and Dadi the words appear when you touch a control and go away after 2.5 seconds.

---

## Orbita

*Orbita* means orbit. A ball runs around a circle. Its horizontal position is one LFO, its vertical position is another, a quarter of a turn apart. A wavefolder creases the circle, and both LFOs change with it.

![Orbita](images/orbita.png)

| Control | What it does |
|---|---|
| Left encoder | speed, from one turn every 2 minutes to about 65 turns per second |
| Left encoder, press | ball back to the start |
| Right encoder | Fold, 0 to 100% |

| Jack | What it does |
|---|---|
| TR1 | ball back to the start |
| TR2 | clock |
| CV1 | speed, 1 V per octave, up to about 520 Hz |
| CV2 | Fold |
| A, B | horizontal and vertical position, ±3 V |
| C, D | the same two waves without the fold, ±3 V |

**Fold.** At 0 you have a circle and two clean sines. As you turn it up, the waves get up to five times bigger and bounce back every time they hit the edge. The corners stay sharp.

**Clock.** After two clocks less than 8 seconds apart, the ball follows the clock: one turn per clock. The left encoder then multiplies or divides, from x32 to /32, and CV1 has no effect. When no clock arrives for 8 seconds, the ball goes back to its own speed.

**Try this**
- A and B into the left and right pan or level of two sounds: they circle around each other.
- C into a filter and A into its resonance: same movement, one smooth and one creased.
- A slow envelope into CV2: the LFO starts round and grows corners.

---

## Quadriade

A *quadriade* is a chord of four notes. The app is an 8-step sequencer, and each step is a chord: root, third, fifth and seventh, one per output.

![Quadriade](images/quadriade.png)

| Control | What it does |
|---|---|
| Left encoder | choose the step |
| Left encoder, press | the sequence ends at this step |
| Right encoder | change the highlighted value |
| Right encoder, press | switch between note and chord type |

| Jack | What it does |
|---|---|
| TR1 | next step |
| TR2 | back to step 1 |
| A, B, C, D | root, third, fifth, seventh. 1 V per octave, C1 = 0 V |

**The screen.** Each column is a step, with its four notes drawn as bars. The lit column is the one playing, the line below marks the one you are editing. A single dot means the step is past the end of the sequence.

**Roots** go from C1 to B4. **Chord types:**

| On screen | Chord | Semitones |
|---|---|---|
| Magg7 | major seventh | 0 4 7 11 |
| Min7 | minor seventh | 0 3 7 10 |
| Dom7 | dominant seventh | 0 4 7 10 |
| MinMa7 | minor with major seventh | 0 3 7 11 |
| Semidim | half-diminished | 0 3 6 10 |
| Dim7 | diminished seventh | 0 3 6 9 |
| Aum7 | augmented with major seventh | 0 4 8 11 |
| Sus4 | seventh with suspended fourth | 0 5 7 10 |

**Good to know**
- Before the first clock, the outputs give the step you are editing. Use it to tune your oscillators and to listen to a chord.
- The reset waits for the next clock. If it arrives within 10 ms after a clock, it applies at once, so clock and reset can come together.
- There is no gate output. Send the clock to your envelope as well.

**Try this**
- Four oscillators into one filter, with the clock also opening a VCA.
- Only two outputs, for example A for the bass and D for a lead that follows the harmony.
- End the sequence at step 3 and clock it against a 4-step drum pattern.

---

## Numeri

*Numeri* means numbers. Four trigger sequencers, one per output, each from 1 to 16 steps long. The big numbers are the steps being played. A number lights up when its step has a trigger.

![Numeri](images/numeri.png)

| Control | What it does |
|---|---|
| Left encoder | choose the sequencer, A to D |
| Left encoder, press | the sequence ends at the framed step |
| Right encoder | choose the step |
| Right encoder, press | add or remove the trigger |
| Up button | clock source: TR1 or its own input |

| Jack | What it does |
|---|---|
| TR1 | clock for all four |
| TR2, TR3, TR4 | own clock for B, C and D, if switched on |
| CV1 | a gate above 2 V sends all four back to step 1 |
| A, B, C, D | triggers |

**Editing.** Turn the right encoder and a frame appears around the step you are choosing, for 2.5 seconds. The sequence keeps playing underneath. If the frame is not there, the first press only makes it appear, so you never change a step by mistake. A dashed frame means the step is past the end: you can set a trigger there, but it plays only if you make the sequence longer.

**Own clock.** A small bar above the number means the sequencer uses its own input. A always follows TR1.

**Different lengths.** The four sequencers start with 16, 12, 7 and 5 steps, so they drift apart and take a long time to line up again. That is the point of the app.

**Try this**
- Kick, snare, hat and a percussion sound, with lengths 16, 16, 15 and 7.
- Two sequencers on TR1 and two on a slower clock.
- One output into CV1 as a reset: the pattern rewrites its own length.

---

## Pentacolo

*Pentacolo* means pentacle. Every point of the figure is a note. Four voices walk around the points, each with its own trigger. When a voice plays, a line shoots out of its point along the side of the star and cuts the screen.

![Pentacolo](images/pentacolo.png)

| Control | What it does |
|---|---|
| Left encoder | choose Chaos, Blood or Forma |
| Right encoder | change its value |
| Right encoder, press | new random notes everywhere |

| Jack | What it does |
|---|---|
| TR1, TR2, TR3, TR4 | play the next point for voice A, B, C, D |
| CV1 | a gate above 2 V sends every voice back to its first point |
| CV2 | adds to Chaos |
| A, B, C, D | the four voices. 1 V per octave, C1 = 0 V, from C1 to B4 |

**Chaos** is the chance that a note changes when a voice plays it. At 0 the melody never changes. At 100 every note is new. The four voices share the same notes, so a note changed by one voice is heard by the others when they get there.

**Blood** is the scale. All the scales start from C.

| On screen | Scale |
|---|---|
| FRIGIO | Phrygian |
| LOCRIO | Locrian |
| ARMONICA | harmonic minor |
| DOMINANTE | Phrygian dominant |
| UNGHERESE | Hungarian minor |
| NAPOLET | Neapolitan minor |
| DIMINUITA | diminished, whole step first |
| CROMATICA | chromatic |

The notes are moved to the nearest one in the scale only when they play. Go back to the previous scale and you find the same melody, as long as Chaos has not touched it.

**Forma** is the figure. *Pentacolo* has 5 notes. *Dodici* (twelve), *Diamante* (diamond) and *Dodecaedro* (dodecahedron) have 12, and the four voices start three points apart.

**Try this**
- Set Chaos to 0 and press for new notes until you like the melody. Then raise it to 5 or 10: the melody mutates slowly.
- Drive the four triggers with Numeri from a second module, or with any four rhythms.
- A slow LFO into CV2: stable phrases, then storms.

---

## Nervo

*Nervo* means nerve. It is a string, stretched across the screen. A trigger plucks it: it snaps, shakes and dies out. The four outputs are four points of the same string, so they move together but never in the same way.

This is a source of CV, not a sound: the string vibrates at most 30 times per second.

![Nervo](images/nervo.png)

| Control | What it does |
|---|---|
| Left encoder | choose Tensione, Freno or Punto |
| Right encoder | change its value |
| Right encoder, press | pluck |

| Jack | What it does |
|---|---|
| TR1 | pluck |
| TR2 | pluck upside down, from the opposite side |
| TR3 | a hand stops the string |
| TR4 | pluck at a random point, up or down |
| CV1 | adds to Tensione |
| CV2 | adds to Punto |
| A, B, C, D | four points of the string, left to right, ±3 V |

**Tensione** (tension) is the speed, from one vibration every 6 to 7 seconds to 30 per second.

**Freno** (brake) is how soon the string stops. At 0 it can shake for up to about 12 seconds.

**Punto** (point) is where you pluck, from the left end to the right end. Near an end the movement is sharp and uneven, in the middle it is wide and regular.

**Good to know.** The string remembers. A new pluck adds to the movement that is already there, so fast triggers keep giving different shapes.

**Try this**
- One pluck, four destinations: filter, wavefolder, pan and reverb level.
- Tensione low and Freno at 0: one trigger every bar gives a slow, organic drift.
- Tensione high and Freno high: four different percussive envelopes that go positive and negative.

---

## Spigolo

*Spigolo* means sharp edge. A point travels around a figure at audio speed: its horizontal position comes out of A and its vertical position out of B. The shape you see is the sound you hear, in stereo.

It starts from a circle, which is a pure sine.

![Spigolo](images/spigolo.png)

| Control | What it does |
|---|---|
| Left encoder | choose Angoli, Denti, Giro or Piega |
| Right encoder | change its value |
| Right encoder, press | *spezzato* (broken) or *continuo* (continuous) |
| Up, down buttons | octave, C0 to C5 |

| Jack | What it does |
|---|---|
| TR1 | sync: the wave restarts |
| CV1 | pitch, 1 V per octave |
| CV2 | adds to Angoli |
| CV3 | adds to Giro |
| CV4 | adds to Piega |
| A, B | the figure, left and right, ±3 V |
| C | sine, one octave below |
| D | clean sine |

**Angoli** (corners) goes from the circle to 24 sides, then fewer and fewer: 5, 4, 3, down to 2.5, which is the pentacle. Values with a fraction draw stars. Fewer corners, brighter sound.

**Denti** (teeth) tilts the sides, like the blade of a saw. It has no CV. On the circle it does nothing.

**Giro** (turn) rotates the figure, to the left below zero and to the right above. Up to 50 it is slow, at most 3 turns per second: the sound moves between left and right. Above 50 the rotation follows the note and becomes timbre. The note itself stays the same. On the circle it does nothing.

**Piega** (fold) goes from -100 to 100. Above zero it folds the figure at the edges. Below zero it turns A and B down, to silence at -100. C and D are not affected.

**Broken or continuous.** With *spezzato* the figure restarts at every cycle. With *continuo* it goes on from where it was. You hear the difference with fractional Angoli and with Giro. With whole numbers of corners and no rotation the two are the same.

**CV4 as a VCA.** Set Piega to -100 and send an envelope into CV4. 3 V opens the sound fully, and anything above that starts to fold. One envelope controls both volume and timbre.

**CV3.** With Giro at 0, the rotation becomes timbre above 1.5 V.

**Good to know.** The module works at 16.7 kHz. High notes with sharp settings are rough, and that is a limit of the hardware.

**Try this**
- A and B into an oscilloscope in X/Y mode: you see the same figure as on the screen.
- A slow LFO into CV2: the figure melts from circle to star.
- D into the sync input of another oscillator, so the two stay locked together.

---

## Calcio

*Calcio* means kick. It is a model of a round drum skin with eight ways of vibrating, plus the beater, the air and the shell. You choose where the ball hits the skin, and the sound changes.

![Calcio](images/calcio.png)

| Control | What it does |
|---|---|
| Left encoder | choose the parameter |
| Right encoder | change its value |
| Right encoder, press | hit |
| Left encoder, press | move the ball: left encoder sideways, right encoder up and down. Press again to finish |

| Jack | What it does |
|---|---|
| TR1 | kick |
| TR2 | a hand stops the skin |
| TR3 | kick at a random point |
| TR4 | clock for the groove, in sixteenth notes |
| CV1 | pitch, 1 V per octave |
| CV2 | adds to the selected parameter |
| A | kick only |
| B | skin only, without beater and air |
| C | groove only: ghost hits and rumble |
| D | envelope of the kick, 0 to 3 V |

### The kick

**Tipo** (type) is one continuous line, from electronic (*elettro*) to drum kit (*batteria*) to organic (*organico*). Between the names you find the hybrids. An organic kick is never the same twice.

**Nota** (note) goes from C1 to C3. **Coda** (tail) goes from dry to long. **Mazza** (beater) goes from soft felt to hard wood.

**The ball.** In the centre you hear the deep note of the skin. Towards the edge you hear the higher ones. Two points at the same distance from the centre also sound a little different, as if you were listening from one side.

The parameters change at the next hit, not on the one that is ringing.

### The groove

The groove fills the space between one kick and the next. It needs a clock in TR4.

Each kick is step 1. **Colpo 2, 3 and 4** (hits 2, 3 and 4) are the levels of the three sixteenths after it. Every new kick starts the count again, so the groove follows any kick pattern.

**Scia** (trail) decides what those hits are. At 0 they are ghost notes, small hits around the ball. At 100 they are a low rumble that swells between the kicks. In the middle you have both.

**Nota code** (note of the tails) tunes the whole groove against the kick, in semitones, from one octave below to one octave above. At 0 they play the same note. A new value is heard at the next ghost hit.

The kick comes out of A and the groove comes out of C, so each one can have its own level and effects. To hear both, patch both.

**No groove?** Check three things: the clock in TR4, at least one Colpo above 0, and the time between clocks, which must be between 20 ms and 2 seconds. If the clock stops, the rumble fades out.

**Try this**
- Kick in TR1 on every beat, sixteenths in TR4, all three Colpo at 100 and Scia at 100, A and C into the mixer: rumble techno from one module.
- A straight into the mixer and C through a reverb or distortion: the kick stays dry, the tails get dirty.
- C through a VCA with D inverted on its level: the rumble makes room for the kick.
- D into the VCA of a bass, inverted, for a real sidechain.
- A slow LFO into CV2 with Mazza selected: a drummer who never hits twice with the same strength.

---

## Operatori

*Operatori* means operators, the oscillators of an FM synth. Here they are two big letters, A and B. Far apart they are two clean sines. The closer they get, the more each one modulates the other, and when they mix you get full FM.

The letters show what you hear: every row moves with the wave of that oscillator, and where they overlap white turns back to black.

![Operatori](images/operatori.png)

| Control | What it does |
|---|---|
| Left encoder | choose Vicino, Rapporto, Ritorno or Colpo |
| Left encoder, press | one hit by hand, at full force |
| Right encoder | change its value |
| Right encoder, press | *scambio* (exchange) or *intreccio* (tangle) |
| Up, down buttons | octave, C0 to C5 |

| Jack | What it does |
|---|---|
| TR1 | hit: the letters crash together and go back |
| TR2 | sync: both waves restart |
| CV1 | pitch, 1 V per octave |
| CV2 | adds to Vicino |
| CV3 | adds to Rapporto |
| CV4 | adds to Ritorno |
| A, B | the two letters, ±3 V |
| C | both letters together |
| D | sine, one octave below A |

**Vicino** (close) is the distance between the letters, so it is the amount of FM. It starts gently and gets strong when they touch.

**Rapporto** (ratio) is how fast B runs compared with A: 0.25, 0.5, 0.75, 1, 1.25, 1.41, 1.5, 2, 2.41, 3, 3.5, 4, 5, 6, 7 or 8. Whole numbers sound like notes, 1.41 and 2.41 sound like bells. CV3 moves from one ratio to the next, without sliding.

**Ritorno** (feedback) makes each letter modulate itself too, from a sine towards a saw.

**Colpo** (hit) is how hard TR1 throws the letters together. They meet in about 10 ms and drift back in about half a second. It has no CV. At 0, TR1 does nothing.

**Exchange or tangle.** With *scambio* each letter receives the other one clean, and the sound stays in tune and clear. With *intreccio* each one receives the other already modulated, so they chase each other. Near the end of Vicino it gets wild.

**Good to know.** The module works at 16.7 kHz. On high notes the FM is held back to keep the sound under that limit, and above 7.5 kHz B drops by an octave.

**Try this**
- Vicino 0, Rapporto 1.41, Colpo 80 and a rhythm into TR1: every note is a bell.
- An envelope into CV2 and the same gate into a VCA: the classic FM bass, with Rapporto at 1 or 2.
- A left and B right: two different sounds that share the same movement.

---

## La Mosca

*La mosca* means the fly. There is one inside the screen, and it does what it wants. It flies, turns, lands, walks, cleans its front legs and leaves again. Where it goes and what it does come out as CVs and triggers, and you can hear it buzz.

![La Mosca](images/mosca.png)

| Control | What it does |
|---|---|
| Left encoder | choose Taglia, Nervi, Volo or Sonno |
| Right encoder | change its value |
| Right encoder, press | C *a scatti* (triggers) or *in volo* (a gate while it flies) |
| Up button | scare it away |
| Down button | make it land |

| Jack | What it does |
|---|---|
| TR1 | scare it away |
| TR2 | make it land; if it is already down, it rests longer |
| CV1 | adds to Taglia, 1 V per octave on the buzz |
| CV2 | adds to Nervi |
| CV3 | adds to Volo |
| CV4 | adds to Sonno |
| A, B | horizontal and vertical position, ±3 V |
| C | triggers of 10 ms, or a gate, 0 to 5 V |
| D | the buzz |

**Taglia** (size) goes from a gnat, about 440 wingbeats per second, to a big fat fly, about 80. In the middle there is a housefly, about 190. With CV1 a higher note also makes the fly smaller.

**Nervi** (nerves) is how often it turns. More nerves, more triggers.

**Volo** (flight) is how fast it flies. It walks a bit faster too.

**Sonno** (sleep) is how often it lands and how long it stays down. At 0 it never lands on its own.

**The output C.** *A scatti*: one trigger at every turn, landing, take-off and step, so a walk is a quick burst. *In volo*: high as long as it is in the air.

**How real is it?** The movements follow what biologists measured on real flies:
- Flies go straight and then turn sharply, by [about 90°](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC1831497/), with many short stretches and a few long ones.
- A turn takes [about 70 ms](https://pmc.ncbi.nlm.nih.gov/articles/PMC5634948).
- A housefly beats its wings [130 to 190 times per second](https://pmc.ncbi.nlm.nih.gov/articles/PMC9504876), depending on how it is measured.
- The buzz [changes with the side you hear it from](https://research-information.bris.ac.uk/en/publications/sound-radiation-around-a-flying-fly/): the wingbeat in front, the octave above at the sides, a breath of air behind.

The speed is slowed down, or you would not see it. How often it lands is our own choice.

**Good to know.** The buzz follows CV1, but it always wanders a little: it is a fly, not an oscillator. It is louder and brighter when the fly is close, and silent when it is down.

**Try this**
- A into a quantizer, B into a filter and C into an envelope: the fly plays your synth.
- A into the pan and D into the audio input of a panner: it flies around your head.
- A slow clock into TR1 and Sonno at 100: it sleeps, jumps at every clock and goes back to sleep.

---

## Vettore

*Vettore* means vector, as in vector synthesis. There are four letters in the corners, A, B, C and D, and each one is a wave. A ball travels between them and never stops, and a small moon orbits the ball. The moon is what you hear: near a letter you hear that wave, in the middle you hear all four.

![Vettore](images/vettore.png)

| Control | What it does |
|---|---|
| Left encoder | choose Percorso, Tempo, Luna, Giri, Onda A, Onda B, Onda C or Onda D |
| Left encoder, press | launch the ball by hand |
| Right encoder | change its value |
| Up, down buttons, on an Onda | octave of that letter, from -2 to +2 |
| Up, down buttons, on the others | octave of all four letters, C0 to C6 |

| Jack | What it does |
|---|---|
| TR1 | launch: the ball starts its path again, or takes a new one |
| TR2 | sync: all four waves restart |
| CV1 | pitch, 1 V per octave |
| CV2 | moves the ball to the right |
| CV3 | moves the ball up |
| CV4 | faster laps |
| A | the sound, ±3 V |
| B | the same sound arriving later, with the moon a quarter turn behind |
| C, D | horizontal and vertical position of the moon, ±3 V |

**Percorso** (path) is the road of the ball:
- *Cerchio*: a circle.
- *Otto*: a figure eight.
- *Lettere*: along the edges, from letter to letter.
- *Rimbalzo*: straight lines that bounce off the edges.
- *A caso*: random curves, always towards a different letter.

**Tempo** (time) is the length of one lap, from 30 ms to 21 seconds. With *Rimbalzo* and *A caso* it is the length of one stretch.

**Luna** (moon) is how far the moon is from the ball. At 0 there is no moon, and you hear the ball itself.

**Giri** (turns) is how many times the moon goes around in each lap, from 1 to 32. While you turn Luna or Giri on the first three paths, the screen shows the flower that the moon draws.

**Onda A, B, C, D** (wave) is the wave of each letter. There are ten: sine, triangle (*triangolo*), saw (*sega*), square (*quadra*), three named after our other apps (*orbita*, *spigolo* and *nervo*), an organ (*organo*), a throat (*gola*) and glass (*vetro*).

**Good to know.** Every launch sends the ball back to the start of its path. If the triggers in TR1 are closer together than one lap, Cerchio, Otto and Lettere never get to the end. Leave TR1 empty and the ball runs free. On very high notes a letter set to a high octave drops down, because the module works at 16.7 kHz.

**Try this**
- A left and B right: the sound opens up in stereo.
- A slow lap on Cerchio, Luna at 100 and Giri at 12: a drone that is never still.
- The shortest Tempo and Giri at 32: the movement becomes part of the timbre.
- Letter A at -2 and letter D at +2: the melody jumps four octaves along the path.
- The gate of your sequencer into TR1 and a VCA, with Tempo as long as the note: every note has the same moving attack.
- C and D into a filter and a pan: the rest of the patch follows the moon.

---

## Grani

*Grani* means grains. The sound that enters CV1 stays in memory for about a second and a half: it is the shape in the middle of the screen. The app cuts small pieces out of it, the grains, and plays them from the four outputs, each in its own way. Every dot that flies away from the sound is a grain.

![Grani](images/grani.png)

| Control | What it does |
|---|---|
| Left encoder | Punto, 0 to 100 |
| Left encoder, press | freeze: the memory stops recording, the grains go on |
| Right encoder | Grana, 10 to 500 ms |
| Right encoder, press | the right encoder switches to Nuvola, 0 to 100, and back |

| Jack | What it does |
|---|---|
| CV1 | the sound goes in here |
| CV2 | adds to Punto |
| CV3 | adds to Grana |
| CV4 | adds to Nuvola |
| TR1 | with a cable, one grain per output at every trigger; without, the grains start by themselves |
| TR2 | freezes while the gate is high; if you froze it by hand, the gate lets it go |
| A | the grains as they are |
| B | one octave up |
| C | one octave below |
| D | backwards |

**Punto** (point) is where the grains are taken: 0 is now, on the left of the screen, 100 is about a second and a half ago, on the right. While you turn it, a dotted line shows the place.

**Grana** (grain size) is how long each grain is. Short ones make dust and new timbres, long ones keep the melody.

**Nuvola** (cloud) is how many grains there are, up to three at a time on each output, and how far they scatter around Punto. At 0 they follow each other in order, at 100 they come from everywhere.

**The dots.** B flies up, C falls down, A goes up to the right, D goes down to the left.

**Good to know.**
- The outputs carry only the grains: mix the dry sound yourself.
- The memory has 8 bits per sample at 16.7 kHz, so it is darker and dustier than a modern delay. We like it.
- CV1 is a control input doing an audio job. The full range is ±3 V: louder peaks are rounded off. A hot oscillator may need an attenuator.
- The memory is empty when you switch the module on. Nastro and Dadi use the same memory, so opening one of the three erases the sound of the others.

**Try this**
- One long note in, freeze, then turn Punto slowly: you walk inside the note.
- A left, B right, C in the middle, and a reverb after them: one note becomes an orchestra.
- Drums in, Nuvola at 0 and a clock into TR1: the beat comes back in slices, and D plays them backwards.
- A slow LFO into CV2 with the sound frozen: the module plays by itself.
- Grana at the shortest, Nuvola at 100: a cloud of dust.

---

## Nastro

*Nastro* means tape. It is a small tape machine with two modes. In **Loop** you record a few seconds, and they play in a loop at the speed you like, in both directions. In **Delay** it is a tape echo. The screen shows only the two reels: through their windows you see the tape winding from one to the other, and they turn as the tape really moves.

![Nastro](images/nastro.png)

| Control | What it does |
|---|---|
| Left encoder | Velocità, the speed |
| Left encoder, press | Loop: record; press again to close the loop and play it. Delay: freeze, press again to let go |
| Right encoder | value of the parameter |
| Right encoder, press | go to the next one |
| Up button | stop the tape, start it again |
| Down button | backwards |

The right encoder moves through six parameters:

| Loop | Delay |
|---|---|
| Lungo, the length of the loop | Tempo, the time between repeats |
| Inizio, where the loop begins | Ripeti, how many repeats |
| Durata, how much you record next time | Durata, the longest time |
| Testine, the heads | Testine, the heads |
| Wet/Dry | Wet/Dry |
| Modo | Modo |

| Jack | Loop | Delay |
|---|---|---|
| CV1 | the sound goes in here | the same |
| CV2 | speed, 1 V per octave | speed of the repeats |
| CV3 | adds to Inizio | adds to Ripeti |
| CV4 | adds to Lungo | adds to Tempo |
| TR1 | back to the start of the loop | clock |
| TR2 | records while the gate is high, then plays | freezes while the gate is high |
| TR3 | backwards while the gate is high | the same |
| TR4 | stops the tape while the gate is high | the same |
| A, B | the sound, ±3 V | the same |
| C | a trigger every time the loop starts | a trigger at every repeat |
| D | position in the loop, 0 to 5 V | position in the repeat, 0 to 5 V |

**Velocità** (speed) moves in steps that are also musical intervals: 1/16, 1/8, 1/4, 1/3, 1/2, 2/3, 3/4, 1, 3/2, 2, 3 and 4. Below zero the tape runs backwards. The motor takes a moment to change speed, so the pitch slides, and when you stop the tape the sound sinks and dies.

**Wet/Dry** mixes the tape with the sound coming in. At 100 you hear only the tape, at 0 only the live sound, and at 50 both are full. Loop and Delay each keep their own setting.

**Modo** (mode) switches between Loop and Delay. Changing it empties the tape.

### Loop

**Recording.** A dot blinks between the reels while you record, and you hear the input at A and B. A new recording erases the old one. When the tape is full, it closes the loop by itself.

**Tape stopped.** When the tape is stopped or empty you hear the live sound, even with Wet/Dry at 100.

**Lungo** (length) is how much tape is in the loop, down to a fiftieth of a second. **Inizio** (start) is where the loop begins; with the whole tape in the loop it changes nothing.

**Durata** (duration) is how much you record next time. The memory is always the same, so more time means a darker sound:

| Durata in Loop | Durata in Delay | Sound |
|---|---|---|
| 1.5 seconds | 0.7 seconds | clear |
| 2.9 seconds | 1.5 seconds | darker |
| 5.9 seconds | 2.9 seconds | very dark, almost a telephone |

**Testine** (heads) chooses what comes out:
- *A+B*: the first head from A, and a second head, half a loop away, from B.
- *A* or *B*: that head alone, from both outputs.

### Delay

The tape records all the time, and the heads read it back later. The dot between the reels beats with the repeats.

**Tempo** (time) is the distance between repeats, up to the time set by Durata. When you change it, the pitch slides. With a clock in TR1 it becomes a division of the clock: 1/4, 1/3, 1/2, 2/3, 3/4, 1, 3/2 or 2, and CV4 moves from one to the next. If the result is longer than the tape, it is halved until it fits. The clock can be as slow as one pulse every four seconds; when it stops for longer than that, Tempo goes back to your own value.

**Ripeti** (repeat) is how many repeats you hear. Every repeat is a little darker. Near the top the echo feeds itself and never ends, so **turn it up with care**.

**Velocità** changes the pitch of the repeats, not the time between them: at 2 every repeat climbs another octave, and below zero they come out backwards.

**Freeze** (left encoder press, or a gate in TR2) stops the recording and keeps the last echo turning. The dot stays on.

**Testine** in Delay:
- *A+B*: B plays halfway between the repeats of A, so left and right bounce.
- *A* or *B*: that head alone, from both outputs. B repeats twice as fast.

Changing Durata empties the tape.

### Good to know

- The tape is lost when you switch the module off, or when you open Grani or Dadi, which use the same memory. Opening the other apps keeps it.
- CV1 is a control input doing an audio job. The full range is ±3 V, and louder peaks are rounded off.

### Try this

- A long chord, speed 1/4, A left and B right, and a reverb after them.
- A sequencer into CV2: the tape becomes a sampler that follows the notes.
- Lungo very short and a slow LFO into CV3: a scan through the sound.
- A clock into TR1: the loop, or the echo, stays in time with the rest of the patch.
- A gate into TR4 at the end of the bar: tape stop.
- C into an envelope and D into a filter: the patch breathes with the loop.
- Delay, speed 2, Ripeti around 60: every note climbs into the sky.
- Delay, a few notes, then freeze and play over them with Wet/Dry at 50.

---

## Colpo

*Colpo* means hit. You choose a material and what you hit it with, and the module works out how the piece vibrates: no samples, ten resonances that ring and die like the real ones. The big word is the material, and it bends with the same vibrations you hear, slowed down. The small word is the beater, and the arrow shows where it hits.

![Colpo](images/colpo.png)

| Control | What it does |
|---|---|
| Left encoder | the material: steel, plastic, wood, glass |
| Left encoder, press | hit |
| Right encoder | value of the parameter |
| Right encoder, press | go to the next one |

| Jack | What it does |
|---|---|
| TR1 | hit |
| TR2 | a hand on the piece: it mutes the sound and stops the bounces while the gate is high |
| CV1 | pitch, 1 V per octave |
| CV2 | adds to Punto |
| CV3 | adds to Decay |
| CV4 | moves through the materials, 3 V for each step |
| A, B | the sound, ±3 V, heard from two points of the piece |
| C | envelope of the sound, 0 to 5 V |
| D | a trigger at every hit, bounces too |

**The materials.** *Steel* sings for a long time and keeps its bright partials. *Plastic* is short and dull. *Wood* is in between, warm, and loses its high partials quickly. *Glass* is thin, bright and short.

The right encoder moves through seven parameters:

**Battente** (beater) is what you hit with: *felt*, *rubber*, *wood* or *steel*. A soft beater stays on the piece for longer and gives a round sound. A hard one leaves at once and wakes up the high partials. Wood and steel also add a little voice of their own.

**Nota** (note) is the pitch, from C1 to C7. The names are Italian: DO RE MI FA SOL LA SI are C D E F G A B.

**Decay** goes from a dry tap to a tail that never seems to end. At 50 every material rings naturally.

**Punto** (point) is where you hit, from the centre at 0 to the edge at 100. Each place wakes up different partials.

**Forma** (shape) changes the partials: *bar*, *plate* or *bell*.

**Rimbalzo** (bounce) lets the beater fall and bounce, each time faster and softer. Higher values bounce for longer, and rubber bounces best. At 0 there is a single hit.

**Forza** (strength) is how hard you hit. Low is soft and dark, high is loud and bright, 50 is the natural hit.

Glass is glass. If something happens to it, press an encoder.

**Good to know**
- No two hits are exactly the same: the point moves a tiny bit every time.
- A fast burst of hits adds up, as on a real instrument. The level is held back before it gets out of hand.
- The module runs at 16.7 kHz, so very high notes lose their top partials.

**Try this**
- Steel, bell, felt and Decay at 80: a big slow bell. Put A left and B right.
- Wood, rubber and a low note: almost a hand drum.
- Rimbalzo at 80 and a slow LFO into CV2: every bounce lands in a different place.
- D into the trigger of another voice: it follows the bounces.
- A sequencer into CV1 and a slow wide LFO into CV4: one melody, four instruments.
- Steel with a long Decay and a gate into TR2 on the off beat: you choose when it stops.

---

## Vocali

*Vocali* means vowels. It is a singing voice: a throat made of short pieces of tube that changes shape with the vowel, and something that blows into it. No samples. The vowel fills the screen and shakes with the real wave of the voice. When the voice is silent, it becomes a thin line and stays still.

![Vocali](images/vocali.png)

| Control | What it does |
|---|---|
| Left encoder | the vowel, in small steps, so you can stop between two of them |
| Left encoder, press | voice on or off, when it is continuous |
| Right encoder | value of the parameter |
| Right encoder, press | go to the next one |
| Up button | continuous voice: it always sings, and TR1 does nothing |
| Down button | the voice waits for TR1 |

| Jack | What it does |
|---|---|
| TR1 | after the down button: each trigger makes the voice sing, then it fades with Decay. A long gate holds it |
| TR2 | a random vowel, never the same one twice in a row |
| CV1 | pitch, 1 V per octave |
| CV2 | moves through the vowels, one every half volt |
| CV3 | adds to Breath |
| CV4 | adds to Pressed |
| A | the voice, ±3 V |
| B | a second voice, a fifth above the first |
| C | envelope of the voice, 0 to 5 V |
| D | a trigger at every new vowel |

**The vowels.** There are nine, in a circle: i, e, ɛ, æ, a, ɔ, o, u, y. After the last one you are back at the first.

The right encoder moves through seven parameters:

**Pitch** is the note. The woman sings an octave above the man.

**Breath** is how hard the lungs push, from 2 to 22. At the bottom the voice is almost gone, at the top it is loud.

**Pressed** is how tight the vocal cords are: 0 is soft and full of air, 100 is tight and bright.

**Vibrato** is how much the note trembles. At 0 there is none.

**Glide** is how long it takes to slide from one note to the next, from 5 to 600 milliseconds.

**Voice** chooses who sings. The *man* is written in capital letters, the *woman* in handwriting, the *robot* in binary code. The robot has no breath: it sings in exact semitones and jumps from one vowel to the next.

**Decay** is how long the voice takes to fade after a trigger, from 40 to 5000 milliseconds.

**The second voice.** When the man sings, B is a woman. When the woman sings, B is a man. The robot has another robot. B is a little out of tune and has its own vibrato, like a second person.

**Good to know**
- The module can't tell if a cable is plugged into TR1, so you choose with the up and down buttons.
- Even the shortest trigger opens the voice for a moment.
- The module runs at 16.7 kHz, so the voice has no very high frequencies.

**Try this**
- A left and B right, with a long reverb: a small choir.
- A sequencer into CV1 and a slow clock into TR2: the melody goes on, the words change.
- Down button, short Decay and fast triggers into TR1: a choir of staccato notes.
- The robot, Glide at 5 and a sequencer into CV1 and CV2.
- A slow LFO into CV2: the mouth opens and closes by itself.
- D into the trigger of a percussion voice: it plays every time the vowel changes.

The voice comes from [Chimera](https://www.chimera.audio/) by Jameson Hodge. Thank you Jameson!

---

## Dadi

*Dadi* means dice. Sound goes into CV1, and at every trigger two dice roll across the screen. The left one chooses what happens to the sound, the right one how many pieces the time between two triggers is cut into. The left die suffers what the sound suffers.

![Dadi](images/dadi.png)

| Control | What it does |
|---|---|
| Left encoder | Chance |
| Left encoder, press | roll the dice |
| Right encoder | Mix or Reverb |
| Right encoder, press | switch between the two |
| Up button | hold the left die, press again to let it go |
| Down button | hold the right die, press again to let it go |

| Jack | What it does |
|---|---|
| TR1 | roll the dice |
| TR2 | roll a double, every time, even with Chance at 0 |
| TR3 | holds the left die while the gate is high |
| TR4 | holds the right die while the gate is high |
| CV1 | the sound goes in here |
| CV2 | the left die: 1 V is one, 2 V is two, up to 6 V. At 0 V it is random |
| CV3 | the right die, the same way |
| CV4 | adds to Chance |
| A | the mangled sound, ±3 V |
| B | the clean sound, ±3 V |
| C | the sum of the dice, 0 to 5 V |
| D | a trigger at the start of every piece |

**The left die**

| Number | What happens |
|---|---|
| 1 | cut and stutter: random pieces of what just passed, at random speeds, some backwards, with holes |
| 2 | repeat: each time higher and shorter, until it buzzes. With a 1 on the right die it plays an octave down instead |
| 3 | rip: two pulls backwards in every piece |
| 4 | crash: every piece slows down and stops, and crumples on the way |
| 5 | speed up: every piece climbs up to three octaves |
| 6 | destroy: very few steps of sound, flipping all the time |

**The right die** is the number of pieces, from 1 to 6. When the left die is 6, it is how hard the sound is destroyed.

**Doubles.** When the two numbers are the same, that hit goes into the reverb. The tail stays while the dice go on, and square waves grow around them.

**Chance** is how often the dice hit. When they miss, they show only their outline and the sound passes clean. At 0 they never hit, at 100 they always do.

**Mix** goes from the clean sound at 0 to only the mangled one at 100.

**Reverb** is how long the tail lasts, from about half a second to 6 seconds. At 0 there is no reverb.

**Good to know**
- The dice need a steady trigger to know how long a piece is. They remember a little more than a second of sound, so very slow triggers are treated as if they were that long.
- When the triggers stop, the last effect plays for a while, then the sound comes back clean.
- A small bar under a die means that it is held.
- CV1 is a control input doing an audio job. The full range is ±3 V, and louder peaks are cut.
- Dadi uses the same memory as Grani and Nastro: opening it erases the tape.

**Try this**
- A drum loop into CV1 and a trigger every half bar into TR1. Start with Chance at 30.
- Hold the left die on 2 and let the right one roll: fills that are never the same.
- A trigger into TR2 at the end of every fourth bar: the break falls into the reverb.
- A sequencer into CV2 and CV3: you write the glitches instead of leaving them to luck.
- D into the trigger of another voice: it follows the cuts.
- A left and B right: the clean sound on one side, the disaster on the other.
