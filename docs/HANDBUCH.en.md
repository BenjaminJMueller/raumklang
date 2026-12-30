# Manual

Language: [Deutsch](HANDBUCH.md), English

The app has four steps: Speakers, Sources, Room and Output. A short version of this manual is in the app under *Help* (?) or F1. Every heading with (i) has an explanation behind it.

- [Speakers](#speakers)
- [Sources](#sources)
- [Room](#room)
- [Output](#output)
- [Scenes and projects](#scenes-and-projects)
- [Speaker calibration](#speaker-calibration)
- [In the DAW](#in-the-daw)
- [Troubleshooting](#troubleshooting)

## Speakers

Choose a preset (stereo, quad, 5.1, 7.1.4, ring, dome, cube, donut) or drag the speakers freely in the view. The donut consists of an inner ring facing out and an outer ring facing in, with the audience in between.

Distance and azimuth are measured from the listening position. 0° is the front, positive angles are on the left. Each speaker also has a name, output, orientation, level and delay. Rename, duplicate, disable, remove and the subwoofer setting are in the sidebar under ⋯ or in the right-click menu.

Under *Speaker list* Raumklang reads tables as CSV and layouts of the IEM plug-ins (JSON), drag and drop works too. The table has one line per speaker and headings for name, x, y, z or azimuth, elevation, distance. The origin is the listening position at ear height, x points to the right, y to the front, z up. Without a unit the values are metres, otherwise the unit in the heading counts, such as `x (mm)`. *Save list* writes the setup as CSV, and the file also works as a template.

Under *Floor plan* an image (PNG or JPEG) lies beneath the view from above. For the scale choose *Set scale*, trace a known length in the image and enter how long it is. *Sideways*, *To the front* and *Rotation* put the image in place. If the image file is in the folder of the project, Raumklang finds it on another computer too.

M and S mute or solo single speakers. The panning does not change.

Raumklang checks the setup and chooses the panning method. If the speakers stand at different distances, *Align delay and level* compensates for this using the distances in the layout.

## Sources

A source is an input of the audio interface, a DAW track, an audio file or a test signal (pink noise, sine, clicks). Drag it in the view or set azimuth, elevation and distance. A double-click on a slider resets it, a double-click on the value lets you type.

The sound settings are level, width, reverb send, sub send and distance effect. The EQ of a source has six bands and also acts on the reverb send and sub send. Band 1 is prepared as a high-pass. Under *Radiation* a source gets a directivity and an orientation. When it points away from the listening position, the direct sound becomes quieter and duller.

Raumklang plays audio files (WAV, AIFF, FLAC, Ogg, MP3) without a DAW. Drop files on the window or choose “Audio file …” under *Input*. Dropping creates one source per channel. All files start together and stay sample-aligned. Play and stop are at the top next to the record button, the space bar starts and pauses. With *Loop* a file runs endlessly, otherwise once. *Play when opened* starts playback with the project, for example for installations. The project stores where the files are, not their contents. If they are in the same folder as the project, Raumklang also finds them on another computer.

Under *Motion* the source moves by itself: orbit, figure eight, pendulum, spiral, up and down or random. Every pattern starts at the current position. The Doppler effect can be switched on per source.

## Room

All sources share one reverb. The reverb send of a source sets how much it contributes. The room types are studio, chamber, hall, church and plate.

The decay times for lows, mids and highs can be dragged directly in the curve. There are also room size, pre-delay and the levels of early reflections, cluster and tail. The time view below shows how the reverb sets in after the direct sound.

## Output

This step has the audio device, sample rate, buffer and the routing of the speakers to the outputs. *Test speakers one by one* helps to check the wiring. When the audio interface is unplugged and plugged in again, the app reopens it by itself.

*Listen on* sets where Raumklang plays. *Speakers* sends every speaker to its output on the audio interface. *Headphones, system* renders the configured speakers binaurally, each from its direction, so a mix can be prepared away from the system. *Headphones, free* renders the sources binaurally around the head, independent of the layout.

*HRTF* offers the built-in head model, the dummy heads KU 100 and KEMAR and your own SOFA file. The file can also be dropped onto the window. If it is in the same folder as the project, Raumklang finds it on another computer too.

A parametric EQ with six bands is available per speaker in the *Speakers* step and for all speakers together here. Both act only when playing on speakers. Drag the points in the curve, a double-click switches a band on or off. The filters are bell, low shelf, high shelf, high-pass and low-pass.

The 3D compressor controls all speakers together, so the spatial image stays intact. After it, the limiter caps every output.

A subwoofer only receives signal from sources whose sub send is raised. Crossover (40 to 200 Hz) and sub level are set here. With *Bass management* the main speakers get a high-pass, and the bass then comes only from the subwoofer.

The red button at the top right records the speaker signals after compressor and limiter, as 32-bit floating point WAV. *Recording* offers one multichannel file or one mono file per speaker. With headphone output it records a stereo file.

## Scenes and projects

A scene stores the mix: position, level, width and reverb send of every source, the positions of the DAW tracks and the room. A click on a scene fades to it in the time you set. *Update* overwrites the active scene. Rename, fade time and delete are in the right-click menu.

Projects are saved automatically, and every step can be undone with ⌘Z or Ctrl+Z. On macOS, project files (`.raumklang`) open with a double-click.

## Speaker calibration

Both ways end in a preview. The previous position is dashed, the measured one filled. *Apply* writes the result into the layout, *Undo* takes it back.

<p>
  <img src="screenshots/04-einmessen.png" width="49%" alt="Calibration with microphone, measuring points from above">
  <img src="screenshots/05-einmessen-ergebnis.png" width="49%" alt="Result of the measurement with old and new positions">
</p>

### With a microphone

In the *Speakers* step, click *Calibrate with microphone* under *Calibration*. You need an omnidirectional measurement microphone at ear height. Each speaker plays a sweep in turn.

*Quick* aligns delay and level with one measuring point. *With positions* uses 4 to 12 points (8 by default) to find out where the speakers are as well. Raumklang shows where the microphone goes next and removes the latency of the audio interface.

Swapped cables, silent speakers and a clipping input are reported. This method does not measure the orientation of the speakers.

In a simulation of a ring with 3 m radius, positions measured with 8 points are off by 4 cm on average and about 15 cm at most. With 5 points it is about twice as much. A distance measured with a folding rule or laser improves the result. Raumklang shows the accuracy for every speaker.

### With the iPhone

*Raumklang Messen* runs on iPhones and iPads with LiDAR and captures position and orientation. Aim at the listening position, the direction "front" and then every speaker, and tap *Setzen* (set) each time. Send the file to the computer by AirDrop, mail or cloud and drop it onto the Raumklang window. See the [iPhone app guide](../ios/README.md) (German) for installation and details.

The iPhone does not measure delay and level. For those, use the microphone in *Quick* mode afterwards.

## In the DAW

### Raumklang Quelle

The plugin goes on every track that should play in the room. While the app is running, the track appears there under *From the DAW* and plays through the app's audio interface. The track itself stays silent in the DAW. Up to 32 tracks can play at the same time.

Position, width, level, reverb send, sub send, mute and solo can be automated. Changes made in the app are recorded by the DAW as automation.

Under *Motion* the plugin offers circle, vortex, figure eight, pendulum, up and down and random, in time with the song. You can set the length of one round (1/4 to 32 bars), the extent and the direction. Because the motion depends only on the song position, a bounce sounds like the playback.

Without the app running, the plugin outputs one channel per speaker. The track then needs as many channels as the layout has speakers.

### Raumklang Return

The plugin brings the app's speaker signals into the DAW, for recording and real-time bounces. In Logic, an aux in 7.1.4 fits twelve speakers. With more speakers, further tracks take the rest. For a simple recording, the record button of the app is enough.

### Mute and solo

The DAW's mute and solo buttons do not reach the plugin. *Raumklang Quelle* therefore has its own M and S buttons at the top of its window.

Logic Pro offers a second way: under *Settings → Audio → General*, set *Track Mute/Solo* to *CPU-saving (slow response)*. Logic then does not play muted tracks at all, and the app receives no signal from them.

### Shared layout

The app and the plugins use the same speaker setup. A layout made in the app is available in the DAW right away. The DAW project stores it too.

## Troubleshooting

- The plugins are missing in the DAW: choose *Help → Install plugins* (macOS) or run the setup again (Windows), then restart the DAW.
- A DAW track cannot be heard in the app: compare the sample rates of DAW and app, and check that *Destination* in the plugin is set to *Automatic* or *To the app*.
- Only stereo pairs are shown on Windows: choose ASIO under *Output → Driver*.
- Calibration receives no signal on the Mac: allow access for Raumklang under *System Settings → Privacy & Security → Microphone*.
- macOS does not open the app: run `xattr -dr com.apple.quarantine "/Applications/Raumklang.app"` in Terminal.

For an [issue](https://github.com/BenjaminJMueller/Raumklang/issues), the logs `Audio.log`, `Absturz.log` (crash) and `Update.log` are helpful. They are in the app's data folder:

| System | Folder |
|---|---|
| macOS | `~/Library/Application Support/Raumklang` |
| Windows | `%APPDATA%\Raumklang` |
| Linux | `~/.config/Raumklang` |
