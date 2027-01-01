# How Fauna turns a word into movement

Load **013 Open Throat** and open **Words**. Try **moon** or `/ m uw n`. Apply the line, hold a note and then release it. Watch where the airway narrows and whether air can leave through the nose.

| Sound | Muscle command | Mechanical result |
| --- | --- | --- |
| `m` | Draw the lips together and lower the velum. | The lips meet. Air can still escape through the nose. |
| `uw` | Ease the lip seal, round the outlet, raise the tongue body and lift the velum. | The mouth opens into a longer passage. Holding the key sustains this vowel. |
| `n` | Raise the tongue tip against the ridge behind the teeth and lower the velum. | The tongue closes the oral path farther back. The nasal path opens again. |

## The optional score

Every new factory construction plays with an empty score. With no instructions attached, the note supplies steady resting drive and evolves according to the animal, the played key and the controls. **Detach** stores the original words in the patch but sends an empty sequence to new notes. **Attach** restores the phrase. Empty the text and press **Apply** to erase it.

[The compiler](../src/Lyrics.cpp) looks up English words in CMUdict. A leading slash gives it [phonemes](Phonemes.md) directly. It computes a duration, stress, pitch inflection and a pair of motor commands for each event. Neighbouring vowels influence the tongue and lip muscles left free by a consonant. The commands can change within an event, for instance during a diphthong or when the muscles holding a stop relax.

The editor keeps the labels and stress alongside the compiled events. The audio engine receives a [sequence](../src/Motor.h) with timing, force, pitch bend, mobility, a hold position and 15 signed muscle drives. It has no phoneme lookup. In a construction without a mouth these drives still change excitation, longitudinal tension, constriction, resonator size and damping. Speech-like closures need a connected Mouth.

Each note starts at the beginning of its own copy of the sequence. [Ensemble](../src/Ensemble.cpp) advances the score every 16 samples. Pace changes the timing. A held key sustains the last vowel, and key release allows time for the final consonants. Applying new words changes the next note.

## From force to sound

In a connected [Mouth](../src/Mouth.cpp), each muscle group has a recruitment state, displacement and velocity. The solver integrates active force, elastic recoil, damping and external loads. It starts with the first command already recruited, so an initial lip closure can precede phonation. Contact with the palate, ridge, incisors or opposing lip compresses the tissue and loads the moving parts. A tongue groove or a gap at the sides can pass air during contact. The beak narrows and lengthens the outlet. The two rows of teeth reduce the local aperture independently, so a toothed bill is possible. The previous gap affects the next step through contact loads.

During playback, the previous 16-sample update supplies the mean opening of the vibrating valve, scaled to the mouth's dimensions. This opening and the gap at the back of the glottis admit air. The narrowest oral opening and the nasal port vent a compliant air chamber. The flow estimate is `Q = 2.82 A √Δp` in litres per second with area in cm² and pressure drop in kPa. Air builds up behind a closure. Its pressure feeds back on the jaw, lips and tongue, and reduces the pressure available to drive the [vibrating tissue](../src/AnimalBody.cpp).

* For `s`, air speeds through a narrow groove towards the teeth. Turbulent excitation depends on flow, pressure loss, jet position and an estimated Reynolds number. A narrow jet aimed at the incisors also makes a short, high-frequency wake. The jet weakens as the teeth retract or the gap opens.
* For `p`, `t` and `k`, relaxing the closure releases the trapped air. The same jet calculation produces the transient.
* For `tr`, the pressure can lift a loosely supported tongue tip away from the palate. Air escapes, pressure falls and the tongue springs back. This can repeat under a constant command.

Travelling waves carry the resulting excitation through 32 oral sections and a 22-section nasal branch. Their junctions change with the tissue geometry. The resulting pressure waves radiate at the mouth and nose.

## A sustained note

The final vowel holds its place in the score. Each note has a separate respiratory cycle. Flow, species, velocity and pace affect the rate at which the muscles exert and release force. The jaw and tongue lag behind the respiratory drive by different amounts. Their changing positions alter the throat, nasal port, valve tension and closure. Consonants retain their contact commands. A running pitch centre keeps a long call from settling permanently sharp or flat.

**Motion** and **Contour** adjust the amount of movement. **Pitch lock** narrows the pitch bends. The **Live** strip displays the jaw, tongue, lips and valve excursion from the foreground note over two seconds. The cutaway also reads the oral section areas, dental gap, pressure, flow, sac expansion, fold contact and membrane activity. It shows the amplitude of rapid vibrations and enlarges small movements for visibility.

## Additional anatomy

Two independent side branches exchange energy with the travelling waves. The air sac expands under pressure and recoils as pressure falls. Its changing volume shifts the resonance of the neck and cavity. A second damped resonator represents a flexible membrane. Extension lowers its natural frequency, while pressure and sac inflation tension the edge. Both branches can be closed by setting their controls to zero. Neither branch plays a separate sound.

## Scope and checks

This is a reduced physical model. The neural commands, timing, muscle constants and effective dimensions are designed approximations. Any source can feed a mouth, including fictional adaptations for animals that cannot form speech. The solver uses a single mean-pressure chamber and a flow-dependent stochastic approximation for turbulent eddies. It does not resolve individual muscles in three dimensions or simulate each air vortex. All excitation is generated during playback.

[Mechanics tests](../tests/Mechanics.cpp) check the two ways of entering “moon”, delayed movement after a command, nasal bypass, playable vowels, pressure buildup and release, and pressure-dependent tongue flutter. They also check that without driving pressure a fresh source stays still and the mouth generates no jet sound. The tests also compare dental jets, sac recoil and pressure-dependent membrane activity. Listening tests are still needed to judge intelligibility.
