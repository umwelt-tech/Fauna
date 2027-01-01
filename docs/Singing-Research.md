# Playing a sustained animal voice

The instrument uses the same [pressure-driven source](Animal-Anatomy.md) for every note, whether its score contains one vowel, several syllables or a sentence. A held note sustains its last vowel. Releasing it gives the closing consonants a chance to form.

## Controlling pitch and tone

Experiments on bird sound production found more than one combination of pressures for a given fundamental frequency in the species studied. This is a useful design precedent for expressive controls that share a pitch target. The relevant measurements are in [Elemans and colleagues, Figures 6 and 7](https://www.nature.com/articles/ncomms9978). [Titze's work on pressure and pitch](https://pubmed.ncbi.nlm.nih.gov/2926005/) also motivates retaining some natural coupling. The synth takes the musical liberty of compensating for much of the pitch change. Pressure still affects voicing, attack, texture and a small part of the instantaneous frequency.

The animal profile sets tissue dimensions, passive stress, initial aperture, movement and chamber properties. Each note owns its muscle, pressure, valve, chamber and mouth states. The pitch wheel changes the target frequency. Vibrato, drift and flutter vary tension. Pressure and fold closure change the fraction of a cycle during which air can escape. At low drive or weak adductor recruitment the folds can stop oscillating entirely.

## Movement over time

[Saitou, Tsuji, Unoki and Akagi](https://www.isca-archive.org/interspeech_2004/saitou04_interspeech.pdf) distinguish several kinds of pitch movement in singing. [Bélanger, Traube and Piché](https://www.olivier.ajaxsoundstudio.com/pdfs/belanger_voice_synthesis_icmc2007.pdf) describe controls for a source and filter model, including vibrato, noise and roughness. Their papers concern human voices. We adapted the separation of these controls to the constraints of a real-time instrument.

[Singing.cpp](../src/Singing.cpp) updates recruitment every 16 samples. The timed motor score and the note envelope drive pressure. Velocity influences pressure and closure. The [profile contours](../sound/Calls.inc) supply slower changes in effort, fold contact and inflection. Borrow blends the partner's contour into those movements. Duet gives the partner a complete second instance of the model. The player can vary pitch motion independently of airflow, including on a held vowel.

The vibrato builds gradually. Separate correlated fluctuations change pressure, tension and contact. Each note uses its own repeatable random sequence. The audio-rate source comes from the valve's motion and flow. Pressure and projected level both fall during release.

## Moving cavities

[Riede and colleagues](https://newt.phys.unsw.edu.au/music/people/publications/Riedeetal2006.pdf) measured changes in the vocal tract of singing birds. In Fauna, jaw, tongue and throat movement change the chamber loading. The timed score recruits the articulators of the shared mouth.

[Cook's vocal tract model](https://www.cs.princeton.edu/~prc/PRCThesis.pdf) and the [DAFx discussion of waveguide tract models](https://www.dafx.de/paper-archive/2004/P_311.PDF) informed the pressure-wave approach in [Lyrics.cpp](../src/Lyrics.cpp). Three paths meet at a junction. For areas A, the vector a contains the square roots of the fractions Aᵢ / ΣA. The scattering matrix is **2aaᵀ − I**. With a unit vector it preserves power at the junction. Tests separately exercise the changing aperture, feedback and outgoing radiation.

## Verification

[Source.cpp](../tests/Source.cpp) checks all profiles at two pressure levels over four registers with drift, vibrato and contour motion disabled. It compares measured tissue periods with the note and independently checks the fundamental in the emitted flow. Other checks exercise adduction, loss of voicing and automated parameter changes. [Mechanics.cpp](../tests/Mechanics.cpp) checks pressureless rest, articulator motion and turbulence. These tests measure behaviour. They do not grade intelligibility or resemblance to a particular instrument.
