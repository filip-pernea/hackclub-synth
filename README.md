# note generator
a CLI tool that generates a wav files and piano view with the notes you give it

![image of the piano view](./markdown-images/piano-view.png)
## build
to build, either run the _build.sh_ file or run:
```
g++  main.cpp -o notes
```
note that I have only tested this project on windows using __UCRT64__, but it should work on other systems (I hope)
## use
either one of these work, just make sure the note formats are correct
```
notes [options] "<notes>"
notes [options] -i <file>
```
for options you can edit:
```
-b, --bpm <number>         Tempo in BPM (default: 120.0)
-a, --attack <seconds>     ADSR attack time (default: 0.01, min: 0.0001)
-d, --decay <seconds>      ADSR decay time (default: 0.15, min: 0.0001)
-s, --sustain <level>      ADSR sustain level (default: 0.4)
-r, --release <seconds>    ADSR release time (default: 0.05, min: 0.0001)
-w, --wave <type>          Waveform: sine | sawtooth | square | triangle (default: sine)
-i, --in, --input <file>   Read notes from a separate file instead of argument
-o, --out, --output <file> Output .wav filepath (default: output.wav)
-p, --play                 Play the audio in a loop
```
## note format
```
<note>:<duration>
<note>+<note>+[+...]:<duration>
```
## examples
```
./notes -o melody.wav "D4:e R:e D4:s D4:s F4:s A3:e R:s A3:e R:s A3:e R:s A#3:e R:e A#3:e R:s A#3:e R:s A#3:e A#3:s A3:e R:s"
```
will create the output file "melody.wav" with the melody from Show me love by Robin S. while also showing you the piano view of the song
## modifying frequencies.txt and durations.txt
as you can see in those files the format is one of the folowing:
```
<note> <frequency>
<durationString> <duration>
```
please note that I have not tested the project to use other note types or frequencies, and the actual duration represents 1/(duration), so a duration of 1 is a whole note, and a duration of 16 is a sixteenth note.
## AI disclosure
i have used AI (Google Gemini) for debugging when I was stuck
## roadmap and next steps
I am not really sure of what to do next, but here is a roadmap or something

### done (features done and to be shipped in the next release):
- **audio output**: play the chords you gave it in a loop (#1)

### in progress (next couple of updates):
- **cutoff and resonance** (#2)
- **effects**: chorus, reverb, echo, delay and maybe even more! (#3)
- **another wave generator**: another wave generator for more complex synths! (#4)

### future updates (long term plans or ideas that I may or may not make):
- **user interface**: I really want to make this but I want to make it using html somehow and I dont know how to (yet)
- **actual synth**: turn this into an actual synth project (registering MIDI notes), not only a _sequencer_ if you even want to call it that.