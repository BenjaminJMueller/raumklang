# Raumklang

Language: [Deutsch](README.md), English

Raumklang places sound sources in space, on speakers in any arrangement or binaurally on headphones. It is a free app for macOS, Windows and Linux with two plugins for the DAW. The app talks to the audio interface directly, so no virtual audio devices or other routing software are needed.

[Download the latest version](https://github.com/BenjaminJMueller/Raumklang/releases/latest) for macOS (.dmg), Windows (setup) and Linux (.tar.gz), and see the [installation notes](#installation).

![Raumklang, Speakers step: a ring of eight speakers with three sources](docs/screenshots/01-lautsprecher.png)

Raumklang is an early version (0.1) and was [developed with AI](#developed-with-ai). It has been used in practice with twelve speakers in a ring. What is still missing is listed under [Limits](#limits). The screenshots show the German interface, English can be selected in the *Help* menu (?).

## What Raumklang does

- Presets from stereo to 7.1.4, ring, dome, cube and donut, or up to 128 freely placed speakers, also without a central listening position
- Setups from CSV tables and IEM layouts, floor plan to scale beneath the view
- Up to 64 sources from audio interface inputs, DAW tracks, audio files and test signals
- Panning with VBAP, DBAP or 3rd-order Ambisonics, chosen to suit the setup
- Parametric EQ per source, per speaker and for all speakers together
- Reverb with five room types and separate decay times for lows, mids and highs
- Speaker calibration with a measurement microphone, positions also with the LiDAR sensor of an iPhone
- Headphone playback with a head model, two included dummy heads (Neumann KU 100, KEMAR) or your own SOFA files
- Motion patterns, Doppler effect and directivity per source
- Scenes with a fade time
- Subwoofer with bass management, 3D compressor and limiter
- Recording of the speaker signals as WAV
- Interface in German and English

<p>
  <img src="docs/screenshots/02-quellen.png" width="49%" alt="Sources step with position, sound and motion of a source">
  <img src="docs/screenshots/03-raum.png" width="49%" alt="Room step with the decay time over frequency">
</p>

## First steps

1. Under *Speakers*, choose a preset or place speakers freely.
2. Under *Sources*, add sources and drag them into place in the view.
3. Under *Room*, set the reverb.
4. Under *Output*, choose the audio device, or headphones if there are no speakers at hand.

On first start Raumklang offers a demo that also works on headphones. F1 opens the help. Everything else is in the [manual](docs/HANDBUCH.en.md).

## In the DAW

*Raumklang Quelle* (source) goes on every track that should play in the room. While the app is running, the track appears there by itself and plays through the app's audio interface. This works with up to 32 tracks in any DAW that loads VST3 or AU, even without multichannel tracks. Position and sound can be automated in the DAW.

*Raumklang Return* brings the app's speaker signals back into the DAW, for example for a bounce.

The DAW and the app must run at the same sample rate. The [manual](docs/HANDBUCH.en.md#in-the-daw) has more, including mute and solo in Logic Pro.

## Installation

### macOS

macOS 11 or later, Apple silicon and Intel. Open `Raumklang-<version>-mac.dmg` and drag *Raumklang.app* to *Applications*. The app installs the plugins (AU and VST3) itself on first start.

Raumklang is not notarised by Apple yet. On first start, choose *System Settings → Privacy & Security → Open Anyway*. Up to macOS 14, right-click the app and choose *Open*.

### Windows

Windows 10 or later, 64-bit. Run `Raumklang-<version>-Windows-Setup.exe`. The setup installs the app and the VST3 plugins and asks for administrator rights. If Windows says "Windows protected your PC", click *More info → Run anyway*.

Open multichannel interfaces with ASIO under *Output → Driver* to get every channel on its own.

### Linux

x86_64, from Ubuntu 24.04, Debian 13 or Fedora 40. Unpack `Raumklang-<version>-Linux-x86_64.tar.gz` and run `./install.sh` in the folder, without administrator rights. The VST3 plugins go to `~/.vst3`.

### Updates

On macOS and Windows, Raumklang looks for a new version at every start and installs it after asking, plugins included. On Linux, download the new version and run `install.sh` again.

## Limits

- Without the app running, *Raumklang Quelle* outputs one channel per speaker. This only works in DAWs with multichannel tracks and with up to 64 speakers.
- The DAW's mute and solo do not affect tracks that play through the app. The plugin has its own buttons for this, which can be automated.
- There is no OSC remote control, no Ambisonics input, no head tracking and no EQ suggestion from the speaker calibration yet.
- The iPhone app has not been tried on a real device yet and has to be installed with Xcode.

The [roadmap](docs/ROADMAP.md) shows what is planned and the [changelog](CHANGELOG.md) what has changed (both in German).

## Background

Raumklang grew out of teaching. In seminars and installations the setups change from project to project: a ring in a seminar room, a dome, speakers around a central column. Students work on their own computers, often with more than two channels for the first time. A session should start with sound in the room, not with setting up drivers and virtual audio devices. And it should not crash, not even when devices change or a plugin misbehaves.

## Developed with AI

The code, tests and documentation were written by [Claude Code](https://claude.com/claude-code), an AI coding tool by Anthropic. The idea, the requirements from teaching, the directions for the technical implementation, the design of the interface and the listening tests on real setups come from me.

Panning, reverb and headphone playback follow published methods. Every change goes through automated tests on macOS, Windows and Linux. Both are described in the [technical notes](docs/TECHNIK.en.md). Contributions by the AI are marked as co-authored in the version history.

If you find a bug or know a formula differently, please open an [issue](https://github.com/BenjaminJMueller/Raumklang/issues).

## Documents

| | |
|---|---|
| [Manual](docs/HANDBUCH.en.md) | Operation, calibration, plugins, troubleshooting |
| [Technical notes](docs/TECHNIK.en.md) | Methods, tests, building, references |
| [Raumklang Messen](ios/README.md) | iPhone app for calibration (German) |
| [Roadmap](docs/ROADMAP.md) | Planned features (German) |
| [Changelog](CHANGELOG.md) | What is new (German) |

## License

Raumklang is licensed under the [GNU AGPLv3](LICENSE.md) and builds on [JUCE](https://juce.com). Other components and their licences are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
