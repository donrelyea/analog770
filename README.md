# Analog770

Analog770 is a monophonic instrument for Reason. It is inspired by the Korg 770 (1977).

Not affiliated with, endorsed by, or sponsored by Korg Inc. Korg is a trademark of its respective owner.

It is a universal macOS plugin (VST3, Audio Unit, and a standalone app): two oscillators, ring modulation, a stacked high-pass and low-pass, a singing-level envelope, portamento, auto-bend, and a second vibrato LFO. The panel is labeled **AN-77**. The name in the host is Analog770.

The program is free software under the GNU Affero General Public License v3. The full text is in [LICENSE](LICENSE). JUCE is used under that same AGPLv3 option. Notes on that, and on the synthesized factory sounds, are in [LICENSES.md](LICENSES.md). A hardware summary is in [docs/HARDWARE_NOTES.md](docs/HARDWARE_NOTES.md). Nothing in the plugin is a sample.

## Downloads / Testing

Public macOS universal and Windows x64 builds are on the
[latest release](https://github.com/donrelyea/analog770/releases/latest).
The zip files can be downloaded without a GitHub account.

`Analog770-macOS-universal.zip` has the VST3, the Audio Unit, and the
standalone app. Install steps are in [Install in Reason](#install-in-reason).

`Analog770-Windows-x64.zip` has `Analog770.vst3`, the standalone
`Analog770.exe` when it was built, this file, the licenses, and
`INSTALL-WINDOWS.txt`. Copy the `Analog770.vst3` folder to
`C:\Program Files\Common Files\VST3\` and rescan the DAW.

A `v*` tag publishes both zips. Each push still uploads the same zips as
workflow artifacts, which need a GitHub login.

![AN-77 panel, Manual Organ](docs/screenshots/panel-organ.png)

![Forgetting How](docs/screenshots/panel-forgetting-how.png)

![Traveler sweep](docs/screenshots/panel-traveler.png)

## Install in Reason

1. Copy `Analog770.vst3` to `~/Library/Audio/Plug-Ins/VST3/`.
   The system folder `/Library/Audio/Plug-Ins/VST3/` also works.
   The Audio Unit, if you want it in another host, goes in
   `~/Library/Audio/Plug-Ins/Components/`.
2. In Reason, open **Reason > Preferences > Folders** and make sure
   `~/Library/Audio/Plug-Ins/VST3` (or the system VST3 folder) is listed and
   ticked. Reason scans VST3 on launch.
3. Quit and relaunch Reason. Analog770 shows up on the **Instruments**
   palette under **Relyea**, with a VST3 badge. Add it as an instrument
   device on the rack.
4. If it still does not appear, use **Window > Manage Plugins**, or clear
   Reason's plugin cache (`~/Library/Application Support/Propellerhead Software/Reason/Caches/`,
   or the Reason Studios equivalent on newer installs) and launch again so
   it does a full rescan.

### Unsigned builds

CI uploads an unsigned plugin unless the signing secrets below are set. macOS
will quarantine that download. In Terminal:

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Analog770.vst3
```

Do the same for the `.component` and the `.app` if you copied those over too.
You only need this for an unsigned zip. A stapled Developer ID build does not.

The standalone app is `Analog770.app`. It has the same panel plus an on-screen
keyboard (computer keys play it when the keyboard has focus).

## User presets

Factory programs stay read-only. To keep a sound you dialed in:

1. Set the knobs and sliders.
2. Click **SAVE AS**, type a name, and click **Save**.
3. Later, open the preset menu and pick that name under **User**. Every control
   returns to the saved position.

**SAVE** overwrites the current user preset. On a factory program it asks for a
new name instead. **DEL** removes the current user preset after a confirm.
**FILE** imports or exports a `.an77` preset file, or opens the preset folder.

User presets live outside any one song, so they are still there in the next
project:

- macOS: `~/Library/Audio/Presets/Relyea/Analog770`
- Windows: `Documents\Relyea\Analog770`

A DAW session still stores the current knob positions. It also remembers the
preset name. Songs saved before this feature still load.

## Playing it from Reason's sequencer

The instrument is meant to be played from Reason's note lane and automation
lanes, not from the plugin's own keyboard. Reason's device does not need MIDI
output from the plugin, and Analog770 does not turn MIDI output on.

Create an instrument track, put Analog770 on it, and edit the note clip the
way you would any other rack synth.

**Notes.** Note-on and note-off are applied at the sample where Reason placed
them inside the audio block, not at the start of the block. Overlapping notes
are legato: the pitch moves to the new note (and glides, if portamento is on)
and the envelope does not restart. Release the top note and the pitch falls
back to the note that is still held. Leave a gap between notes when you want
a fresh attack. Percussion is the exception: every new note retriggers the
one-shot, even if the clips overlap a little.

Portamento is the hardware RC lag on the keyboard voltage. **Off** is instant.
**Control** follows the Time knob. **Fixed** is the long special-effect glide
and ignores the knob. The lag keeps the last pitch, so the first note after a
rest still glides when glide is on. Glide is per sample, so a note that starts
halfway through a buffer starts gliding on that sample.

**Pitch bend.** The pitch-bend lane is applied at the bend event's sample,
then eased over about 4 ms so a staircase of bend values does not click. Bend
Range (Play strip) sets the depth. Default is 2 semitones. The BEND knob in
the modulator section is the original auto-bend (down an octave, off, or up
an octave after a delay). It is separate from the MIDI wheel. Auto-bend
restarts only on a new trigger, so a legato slide does not re-bend.

**Pedal and wheel.** Sustain (CC 64) holds the note after note-off until the
pedal lifts. The mod wheel adds vibrato at the Vibrato Speed rate, on top of
whatever the Vibrato knob is doing. Breath (CC 2) and aftertouch drive the
envelope when Trigger is Remote.

**Velocity** does nothing until you turn the Velocity knob up. The original
keyboard had no velocity, so the default is off and every note is full level.

**Priority and legato.** Priority defaults to Last, which is the predictable
behavior for a sequenced lead: the newest overlapping note speaks. Low keeps
the lowest held note instead. Legato defaults to On (single trigger). Turn it
Off to retrigger the attack on every note-on.

**Automation.** Every knob, slider, and switch is a host parameter, so each
one is an automation lane. Continuous controls (cutoffs, pitches, mixer,
times, level, the wheels) glide inside the block, about 4 ms for bend and the
mod wheel and about 10–18 ms for panel knobs. A stepped automation lane does
not zipper. Switches (wave, footage, Bright, envelope mode) change on the
block where Reason moves them; they are discrete positions, not fades.

Shift, Ctrl, or Command while dragging a control is fine adjust. Double-click
resets that control to its default. Alt-drag either Traveler slider, or latch
**GANG**, and the other slider moves by the same amount. That is the
one-handed traveler.

## Panel

The layout follows the original: LFO, VCO I, mixer, VCO II, and output on the
top row; portamento, the two horizontal Traveler sliders, the envelope, and
the modulator on the bottom; a Play strip under that for the things a 1977
keyboard did not have (Age, velocity, MIDI bend range, key track, pulse width,
note priority, legato).

Age adds oscillator mismatch and slow drift. Key Track defaults to 0 because
this instrument's filter was not tracked from the keyboard. The window scales
and keeps its shape. The drawing is vector, so a retina display stays sharp.
There is no audio input on the plugin, so Reason files it as an instrument.
The External wave position is the hardware jack and stays silent here.

![Standalone, with keyboard](docs/screenshots/panel-standalone.png)

## Factory programs

| Program | What it is |
| --- | --- |
| Manual Organ | The manual's power-on tone: 8' triangle, filters open, sustain |
| Forgetting How | Nasal, slightly drifted saw lead, short glide, mild Bright, delayed vibrato |
| Forgetting How 2 | Forgetting How retuned: VCO 2 near the top, stronger vibrato, longer glide, singing held high |
| Forgetting Hook | 4' PWM hook, a little brighter |
| Forgetting Bass | 16' saw, low traveler, a little portamento |
| Buzzy Lead | Strong Bright, delayed vibrato |
| Soft Reed | Narrow pulse, softer filter |
| Open Fifth | Second oscillator a fifth up |
| Sub Bass | 32' saw, low-pass mostly closed, hold |
| Rubber Bass | 16' percussion with the envelope opening the low-pass |
| Bell Third | Ring 1 at a major third, percussion |
| Gong Fifth | Ring 1 at a fifth, long percussion |
| Fixed Clang | Ring 2, the oscillator that does not track |
| Traveler Sweep | Both sliders mid, deep LFO, strong Bright |
| Mandolin Repeat | Envelope retriggered by the LFO |
| Slow Chorus | VCO 1 chorus mode |
| Scale Wind | Keyboard-tracking noise, slow attack |

Demos of each program, original phrases rendered from the synth, are in `demos/`.
`05-buzzy-lead.mp3` includes a pitch bend so the wheel path is audible.

## Build

JUCE 9.0.6 is fetched by CMake and used under the GNU AGPLv3, the same license as this repository. See [LICENSE](LICENSE) and [LICENSES.md](LICENSES.md).

Linux (tests, the renderer, VST3, and the standalone):

```bash
sudo apt-get install -y cmake ninja-build g++ pkg-config \
  libfreetype6-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev \
  libxext-dev libxcomposite-dev libgtk-3-dev libasound2-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/Analog770Render --demos demos
```

Pass `-DANALOG770_JUCE_PATH=/path/to/JUCE` to skip the download.

macOS universal (arm64 + x86_64), deployment target 11.0:

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --parallel
```

Windows x64 (Visual Studio / MSVC). `-A x64` selects the 64-bit generator:

```bash
cmake -S . -B build -A x64 -DJUCE_TARGET_ARCHITECTURE=x86_64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Products land under `build/Analog770_artefacts/Release/`:

- `VST3/Analog770.vst3`
- `AU/Analog770.component` (macOS)
- `Standalone/Analog770.app` on macOS, `Standalone/Analog770.exe` on Windows

## Tests

`Analog770Tests` covers silence before a note, each factory program making a
bounded signal, sample-accurate note-on (a note that starts at sample 200 is
silent before that), legato without a retrigger and with fallback to the held
note, low-note priority, retrigger when Legato is off, percussion retrigger
and key-off being ignored, portamento lag, pitch bend moving the pitch by
about an octave at range 12, the sustain pedal, all-sound-off returning to
exact silence, traveler smoothing (a full-scale cutoff jump does not arrive
in one sample), the low-pass actually removing a high sine in External mode,
a fuzz pass that stays finite and inside ±1, and user-preset files that
round-trip every parameter, reject factory names, and skip corrupt files.

`Analog770PresetTests` saves a full panel through the plugin processor, loads
it back, checks that every parameter matches, and confirms that an older
session blob without a preset name still restores the stored controls.

## CI

`.github/workflows/macos.yml` runs on pull requests and on pushes to `main`. It builds
the universal VST3, AU, and standalone app, runs the unit tests, renders the
audition demos, runs [pluginval](https://github.com/Tracktion/pluginval) 1.0.4
at strictness 5 (GUI fuzzing skipped), and uploads `Analog770-macOS-universal.zip`.

`.github/workflows/windows.yml` runs on the same triggers. It builds the
64-bit Windows VST3 and standalone with CMake and MSVC, runs the unit tests,
runs pluginval 1.0.4 at strictness 5 (GUI tests skipped, in-process), and
uploads `Analog770-Windows-x64.zip`.

`.github/workflows/release.yml` builds both zips when a `v*` tag is pushed,
or when the workflow is dispatched with a tag. The macOS zip is signed and
notarized when the signing secrets below are set, using the same step as the
macOS workflow. Both zips are attached to a public GitHub Release for that
tag. The Downloads / Testing section above links to the latest release.

Per-commit zips are also on the workflow run's **Artifacts** section. Those
need a GitHub login. The macOS artifact contains the plugin bundles,
`demos/`, and this README.

JUCE sources are cached between runs. The compile itself uses ccache when it
is installed. The job is capped at 45 minutes and builds with three parallel
jobs so a private-repo macOS minute budget is not spent on a huge fan-out.

### Signing secrets

The sign-and-notarize step runs only when all of these repository secrets
exist. If any are missing, the artifact is unsigned and still usable after
the `xattr` command above.

| Secret | What it is |
| --- | --- |
| `MACOS_CERT_P12_BASE64` | Base64 of a Developer ID Application `.p12` |
| `MACOS_CERT_PASSWORD` | Password for that `.p12` |
| `APPLE_API_KEY_P8_BASE64` | Base64 of the App Store Connect API `.p8` key |
| `APPLE_API_KEY_ID` | The key's Key ID |
| `APPLE_API_ISSUER_ID` | The issuer ID shown above the keys |
| `APPLE_TEAM_ID` | The 10-character Team ID |

Add them under **GitHub repo > Settings > Secrets and variables > Actions**.

Export the certificate from Keychain Access:

1. Open **Keychain Access**, select the **login** keychain (or wherever the cert lives), and choose **My Certificates**.
2. Find **Developer ID Application: Your Name (TEAMID)**. Expand it so the private key is included.
3. Select the certificate **and** its private key, then **File > Export Items…**.
4. Format: **Personal Information Exchange (.p12)**. Set a password. That password is `MACOS_CERT_PASSWORD`.
5. Base64 it without a line wrap and put the result in `MACOS_CERT_P12_BASE64`:

```bash
base64 -i Certificates.p12 | pbcopy
```

Create the notary key:

1. Go to [App Store Connect > Users and Access > Integrations > App Store Connect API](https://appstoreconnect.apple.com/access/integrations/api).
2. Generate a key with access that can notarize (Admin or App Manager). Download `AuthKey_XXXXXXXXXX.p8`. You can download it once.
3. The **Key ID** is `APPLE_API_KEY_ID`. The **Issuer ID** at the top of the page is `APPLE_API_ISSUER_ID`.
4. Base64 the `.p8`:

```bash
base64 -i AuthKey_XXXXXXXXXX.p8 | pbcopy
```

That clipboard value is `APPLE_API_KEY_P8_BASE64`.

The Team ID is on [developer.apple.com/account](https://developer.apple.com/account) under Membership, and it is also the ten characters in the certificate name. That is `APPLE_TEAM_ID`.

The workflow imports the `.p12` into a temporary keychain, signs the VST3, AU, and app with the Developer ID Application identity and a secure timestamp, submits each bundle to `notarytool` with the API key, then staples the ticket.
