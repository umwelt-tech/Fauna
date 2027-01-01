# How Fauna turns a word into movement

Try **moon** or `/ m uw n`. Apply the line, hold a note and then release it. Watch where the airway narrows and whether air can leave through the nose.

| Sound | Muscle command | Mechanical result |
| --- | --- | --- |
| `m` | Draw the lips together and lower the velum. | The lips meet. Air can still escape through the nose. |
| `uw` | Ease the lip seal, round the outlet, raise the tongue body and lift the velum. | The mouth opens into a longer passage. Holding the key sustains this vowel. |
| `n` | Raise the tongue tip against the ridge behind the teeth and lower the velum. | The tongue closes the oral path farther back. The nasal path opens again. |

## The score

[The compiler](../src/Lyrics.cpp) looks up English words in CMUdict. A leading slash gives it [phonemes](Phonemes.md) directly. It computes a duration, stress, pitch inflection and a pair of motor commands for each event. Neighbouring vowels influence the tongue and lip muscles left free by a consonant. The commands can change within an event, for instance during a diphthong or when the muscles holding a stop relax.

Every note starts at the beginning of its own copy of the score. [Ensemble](../src/Ensemble.cpp) advances the score every 16 samples. Pace changes the timing. A held key sustains the last vowel, and key release allows time for the final consonants. Applying new words changes the next note.

## From force to sound

Each muscle group has a recruitment state, displacement and velocity. The solver integrates active force, elastic recoil, damping and external loads. It starts with the first command already recruited, so an initial lip closure can precede phonation. Contact with the palate, ridge, incisors or opposing lip compresses the tissue and loads the moving parts. A tongue groove or a gap at the sides can pass air during contact. Bird profiles change the outlet geometry and replace the incisor projection with a beak opening.

During playback, the previous 16-sample update supplies the mean opening of the vibrating valve, scaled to the mouth's dimensions. This opening and the gap at the back of the glottis admit air. The narrowest oral opening and the nasal port vent a compliant air chamber. The flow estimate is `Q = 2.82 A √Δp` in litres per second with area in cm² and pressure drop in kPa. Air builds up behind a closure. Its pressure feeds back on the jaw, lips and tongue, and reduces the pressure available to drive the [vibrating tissue](../src/AnimalBody.cpp).

* For `s`, air speeds through a narrow groove towards the teeth. Turbulent excitation depends on flow, pressure loss, jet position and an estimated Reynolds number.
* For `p`, `t` and `k`, relaxing the closure releases the trapped air. The same jet calculation produces the transient.
* For `tr`, the pressure can lift a loosely supported tongue tip away from the palate. Air escapes, pressure falls and the tongue springs back. This can repeat under a constant command.

Travelling waves carry the resulting excitation through 32 oral sections and a 22-section nasal branch. Their junctions change with the tissue geometry. The resulting pressure waves radiate at the mouth and nose.

## Scope and checks

This is a reduced physical model. The neural commands, timing, muscle constants and effective dimensions are designed approximations. The profiles share a speech-capable mouth, including fictional adaptations for animals that cannot form speech. The solver uses a single mean-pressure chamber and a flow-dependent stochastic approximation for turbulent eddies. It does not resolve individual muscles in three dimensions or simulate each air vortex. All excitation is generated during playback.

[Mechanics tests](../tests/Mechanics.cpp) check the two ways of entering “moon”, delayed movement after a command, nasal bypass, playable vowels, pressure buildup and release, and pressure-dependent tongue flutter. They also check that without driving pressure a fresh source stays still and the mouth generates no jet sound. Listening tests are still needed to judge intelligibility.
