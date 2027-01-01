# Designing a sustained animal voice

The design starts with a question. What should remain recognisable if the performer supplies every note and takes as much time as they like to sing it?

## Control and sound source

A note owns a continuous source clock, an effort envelope, a set of slower movements and resonances specific to the selected animal. The pitch target comes from the tuned MIDI note and its controllers. The rest of the system supplies a characteristic way of arriving at that frequency, maintaining pressure and releasing the note.

Experiments on bird sound production found more than one combination of pressures for a given fundamental frequency in the species studied. This is a useful design precedent for expressive controls that share a pitch target. The relevant measurements are in [Elemans and colleagues, Figures 6 and 7](https://www.nature.com/articles/ncomms9978). [Titze's work on pressure and pitch](https://pubmed.ncbi.nlm.nih.gov/2926005/) also motivates retaining some natural coupling. The synth takes the musical liberty of compensating for much of the pitch change. Pressure still affects voicing, attack, texture and a small part of the instantaneous frequency.

The two clocks share the original [Fauna](Fauna-Research.md) excitation tables and pulse mechanisms. Timing within an oscillation can change with closure. The phase map is **p + k sin(2πp)**. It is monotone over the allowed range and preserves the length of a cycle. A wider band-selection margin accounts for the peak local playback speed. This is a practical antialiasing measure. Nonlinear contact, roughness and overload can still introduce upper sidebands.

Paired sources interact. Their permitted relative phase displacement is bounded in the sung voice so that a sustained note can return to pitch. The voice retains pressure noise, interactions with the resonator and changes of register. A mechanical file, click, wing or tymbal does not imply an animal with vocal folds. These sources retain their mechanism and use pitched excitation for musical sustain. In the cicada the return stroke opposes part of the preceding strike to keep the note clear of the low motor rhythm.

## A phrase that can change direction

[Saitou, Tsuji, Unoki and Akagi](https://www.isca-archive.org/interspeech_2004/saitou04_interspeech.pdf) distinguish several kinds of pitch movement in singing. [Bélanger, Traube and Piché](https://www.olivier.ajaxsoundstudio.com/pdfs/belanger_voice_synthesis_icmc2007.pdf) describe controls for a source and filter model, including vibrato, noise and roughness. Their papers concern human voices. We adapted the separation of these controls to the constraints of a real-time instrument.

- A note begins with a finite scoop and an attack that responds to velocity. Breath pressure and mouth posture have their own settling times.
- At a change of key the model adds the remaining pitch distance to a damped second-order system in cents. An analytical step carries position and velocity into the next control interval. Another key can interrupt that movement. No future MIDI events are required.
- Continuous controller movement does not restart a slur. If the user selects global portamento there is only one source of pitch travel.
- A delayed, variable vibrato, correlated fine motion, and a slower deviation with its moving mean removed keep the steady portion alive. They have separate depth controls. The pressure and mouth movements can continue with those pitch controls at zero.
- A lift saves the current transition and relaxes from there. Breath and pitch changes can finish at different rates. The main amp envelope still defines how long a synth voice can remain active.

[Singing.cpp](../src/Singing.cpp) updates the articulation every 16 samples. Excitation, interpolation, resonators and radiation run at the audio rate. Per-note stochastic sources use local, repeatable seeds. The two layers have independent states.

## Moving cavities

[Riede and colleagues](https://newt.phys.unsw.edu.au/music/people/publications/Riedeetal2006.pdf) measured changes in the vocal tract of singing birds. A fixed resonant filter can lose some of that relationship. Some profiles track the source strongly, while larger mammalian resonances move more slowly or stay nearly fixed. Gape, effort, posture, note progress and register affect the tract.

The small side branch draws on [Cook's vocal tract model](https://www.cs.princeton.edu/~prc/PRCThesis.pdf) and the [DAFx discussion of waveguide tract models](https://www.dafx.de/paper-archive/2004/P_311.PDF). Its implementation is in [VoiceBox.h](../src/VoiceBox.h). Three time-varying paths meet at a junction. For areas A, the vector a contains the square roots of the fractions Aᵢ / ΣA. The scattering matrix is **2aaᵀ − I**. At the target areas it preserves power. Interpolating a between targets keeps its length at most one, so the junction cannot amplify the incoming waves. This argument covers that junction only. The moving delay lines, source feedback and filters are checked separately.
