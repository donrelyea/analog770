# Hardware notes

Analog770 is a behavioral model of a 1976/77 monophonic synthesizer sold with a 32-key F-to-C keyboard, two oscillators, a ring modulator, and a stacked pair of cutoff sliders called the Traveler. The plugin panel is labeled AN-77 and does not carry the original badge or logo.

Not affiliated with, endorsed by, or sponsored by Korg Inc. Korg is a trademark of its respective owner.

This note records what published descriptions agree on, where they disagree, and what the plugin does about it. It is a summary, not a reproduction of any manual.

## Sources

- Owner's manual, Keio Electronic Laboratory, Tokyo. A scan is on Archive.org as `korg770ownersmanual`. Used for the block diagram, the envelope shapes, and the list of panel controls.
- Service manual, same maker, circulated as a scan (fdiskc archive). Used only to confirm the blocks: keyboard, trigger detector, two oscillators, traveler, envelope, VCA. It is not a netlist, so the DSP is not a transistor copy.
- Vintage Synth Explorer specification page for the instrument: footages, waveforms, two LFOs, 32 keys, 1976, breath controller, traveler pedal.
- [polynominal.com](https://www.polynominal.com/Korg-770/) technical summary: no velocity, no performance wheels, wood side panels, pitch ranges, and the switch positions for portamento, filter-envelope polarity, vibrato, and auto-bend.
- [sequencer.de](https://www.sequencer.de/syns/korg/770.html) short review: three-position resonance switch with no self-oscillation, and ring-mod modes that differ by keyboard tracking.
- [sounddoctorin.com](https://sounddoctorin.com/synthtec/korg/770.htm), relaying a note from Colin Fraser: the filter is the unpotted earlier design, built with diode arrays, and the octave switch does not shift cutoff (unlike the previous model in the same family).
- Ravenware's page of the same instrument: panel tour of the mixer, the external input, the stacked sliders, and portamento.

## Signal path

Keyboard control voltage goes through a portamento lag into both oscillators. Oscillator 1 has the footage switch and the waveform switch. Oscillator 2 has coarse tune, fine tune, and a mode that can replace its saw with ring modulation or noise. A mixer sums them. The mix passes a high-pass and then a low-pass, then a VCA driven by the envelope. A main LFO can move both cutoffs together, add chorus to oscillator 1, or retrigger the envelope. A second LFO is vibrato. An automatic pitch bend is its own timed ramp, not a wheel.

The power-on example in the owner's manual is an organ-like tone with the filter open and the envelope sustaining. Factory program "Manual Organ" is that idea: triangle, 8', filters open.

### Oscillators

Oscillator 1 footage is 2', 4', 8', 16', 32', 64'. In the plugin, 8' matches the MIDI note. The hardware switch was how a short keyboard reached more of the range. The plugin accepts the full MIDI range, because the host piano roll is the keyboard.

Pitch on oscillator 1 is about ±5 semitones. Waveforms described across the spec pages are triangle, square, saw, a narrower pulse, pulse-width modulation, a chorus position, and external input. Chorus, from the way the manual tells you to use it, is a waveform position whose speed comes from the main LFO. The plugin uses a saw there, moved about ±12 cents by that LFO. Pulse-width modulation uses the same LFO. External was a jack for a guitar, mic, or another synth. This plugin has no audio input, so Reason keeps it on the instrument list, and that waveform is silent. The engine can still accept a buffer, which the tests do.

Oscillator 2 coarse tune spans roughly 16' to 1' (−12 to +36 semitones). Fine tune is about ±5 semitones. Modes are saw, two ring positions, a pitched noise, pink noise, and white noise.

Ring 1 multiplies the two oscillators while both follow the keyboard, so an interval such as a third or a fifth stays put as you play. The manual points at those intervals for bell and gong sounds. The plugin adds a little carrier leak and a soft clip so the product is not a perfect digital multiply.

Ring 2 is the same product with oscillator 2 not following the key. Its pitch is only the coarse and fine knobs, centered near C3, so each note changes the clang. That split is the reading of the sequencer.de note that the two ring settings differ by keyboard tracking. Some panel descriptions also talk about one oscillator modulating the other. There is no separate FM operator in the plugin.

Scale noise is white noise through a band-pass centered on oscillator 2's pitch. Pink and white do not track.

The mixer is an equal-power fade from oscillator 1 to oscillator 2 (or ring, or noise), then a level into the filter. Oscillators are free-running polyBLEP saws and pulses. The triangle integrates a band-limited square. Note-on does not reset phase.

### Traveler

Two 12 dB/octave filters in series, high-pass then low-pass. Each cutoff is a 0–10 slider.

- Low-pass at 0 is nearly closed (around 35 Hz). At 10 it is open (around 15 kHz).
- High-pass at 0 is open (around 18 Hz). At 10 it is closed (around 7 kHz).
- Both near the middle leave a band. If the high-pass sits above the low-pass, the band collapses and the note goes quiet. The manual describes that wide move as a mute.
- Moving both sliders by the same amount slides the band. That is the one-hand gesture. GANG, and Alt-drag, do it on the panel. The filter LFO does it on its own: the shallow position is about one slider unit either way, and the deep position is a little over three.

Bright is Off, Mild, or Strong. Mild matches the manual's weaker resonance position, Strong the stronger one. The review that counts three positions also says the filter does not self-oscillate. The model is a zero-delay trapezoidal state-variable filter with saturation on the way in and out, and with damping that increases as the resonance grows, so the strong setting growls and then levels off.

Each filter has its own envelope switch: off, normal, or reverse. Normal adds the envelope to that cutoff. Reverse subtracts it. The amount is fixed, a few slider units, not a separate knob. Published notes say this model's cutoff does not follow the keyboard, unlike the previous instrument in the family. Key Track on the Play strip therefore defaults to zero.

### Envelope

This is not an ADSR. From the manual's drawings and the control names:

- Attack is the rise.
- Singing level is how loud the note holds.
- The sustain control is a three-way switch (×1, ×10, ×100). The manual uses it for the time after the key is released.
- A range switch (×0.5, ×1, ×10) scales those times.
- Percussion is a one-shot. The drawing runs out on its own and does not wait for key-up. How long it lasts depends on both the sustain switch and the singing level. In the plugin a new note always restarts percussion, even with Legato on, so overlapped stabs still speak.
- Sustain rises, settles at the singing level, holds while the key is down, and falls after note-off over the sustain switch.
- Hold rises straight to the singing level and stays there for the whole key-down. The manual's picture is a level that continues as long as you keep the key. The plugin still releases on note-off, using the sustain switch, so a sequenced note ends with the clip. An endless latch would leave Reason notes hanging.

Trigger is the key, the LFO, or a remote input. LFO trigger restarts the contour once per cycle while a key is held, which is the repeated-note effect the manual compares to plucked strings. Remote, on the hardware, was an external controller. Here it is MIDI breath (CC 2) or aftertouch while a key is held. Until a breath message arrives, remote follows the key so a program is not silent by mistake.

Slider times are exponential, then multiplied by the range switch, then capped (attack 4.5 seconds, release 6.5 seconds) so the longest setting still finishes inside the reported tail.

### Modulation, glide, and the keyboard

- The main LFO is a triangle from about 0.04 Hz to 36 Hz. It feeds chorus, the traveler, and envelope repeat.
- Vibrato is a second LFO. The spec pages list off, normal, and delayed. Delay waits about 0.4 seconds, then fades in. The mod wheel adds more vibrato at that same rate.
- Auto-bend is a timed octave ramp, down, off, or up, after its own delay. It starts again only when the envelope retriggers, so a legato overlap does not re-bend. MIDI pitch bend is separate, applied on the sample the host scheduled, and scaled by Pitch Bend Range (default two semitones).
- Portamento is a lag on the keyboard voltage, one time-constant in semitones, the way a volts-per-octave lag behaves. Fixed is a long glide of about 1.75 seconds and ignores the knob. The manual presents that long glide as an effect. Off is instant. Control follows the knob from a few milliseconds to about 1.6 seconds. The lag remembers the last pitch, so the first note after a rest still glides when glide is on.
- Note priority defaults to last, with low available. Last-note fits sequenced overlaps: the newest note speaks, and releasing it returns to whatever is still held. The original keybed's priority is not clearly stated. A resistor chain from this period is often lowest-note, which is why Low is on the Play strip.
- Legato on, the default, is single trigger: an overlap glides and does not restart the attack, except in percussion. Legato off retriggers every note-on.
- The sustain pedal (CC 64) holds the gate after note-off until the pedal comes up.
- Velocity does nothing at zero. The hardware keyboard had none. The Velocity knob opens the VCA from velocity when it is turned up.
- Age is not a 1977 control. It sets a small fixed oscillator mismatch and a slow wander on both pitches and the filter. Zero is steady.

## Left out on purpose

- No part-by-part copy of the diode filter. The traveler is a nonlinear 12 dB pair aimed at the same moves: sliding the band, going quiet when the sliders cross, and a resonance peak that does not become a sine.
- The manual does not print attack and release in seconds. The shapes follow the drawings. ×1 is short, ×10 is a medium tail, ×100 is long.
- There is no foot-pedal jack and no breath-controller hardware. Both cutoffs are automatable, which covers the pedal, and CC 2 or aftertouch covers the remote input.
- Notes are not limited to the original 32 keys.
- Hold does not drone on after note-off.
- External input is not a plugin bus, so hosts treat the device as an instrument. That waveform position is silent.
