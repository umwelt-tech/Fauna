# Animal anatomy

In **Construction** a source supplies mechanical energy and a connected body can store, dissipate or radiate that energy. The selected portrait supplies proportions and a phrase contour. You can replace its organs independently. All sources and resonators have state local to each playing note.

## Mechanical sources

The [source solver](../src/Exciter.cpp) advances a separate system for each active organ. The movement, contact and energy readouts drive the [3D parts](../src/Organs.inc). Fast cycles are slowed or represented by their envelopes for the display. The following are design reductions for music.

- **Larynx and syrinx** use the pressure-driven valve model below. The syrinx enables differently tuned interacting bronchial margins.
- **Baleen fold** uses a contacting fold and pad. A spring tracks the opposing pad, and delayed flow through a compliant return path changes the pressure drop. The design draws on [Elemans and colleagues' work on baleen whale sound production](https://www.nature.com/articles/s41586-024-07080-1).
- **Phonic lips** have a nasal pressure reservoir and opposing edges. Preload controls how long the gap closes. The inspiration is [Madsen and colleagues' study of toothed whales](https://marinebioacoustics.wordpress.com/wp-content/uploads/2023/03/madsen_et_al_2023_sound_production_science.pdf#page=1). The playable mechanism operates in a musical register. It does not simulate ultrasonic ranging or propagation in the ocean.
- **File & scraper** converts the closing stroke into successive impacts. Each passing tooth transfers energy into two resonant wing modes. The return stroke lifts the scraper.
- **Tymbal** has three to ten ribs with distinct loading and return thresholds. Each snap excites the cuticle and cavity. See the [cicada tymbal study in Nature Communications](https://www.nature.com/articles/s41467-025-65149-5).
- **Wings** use coupled wing roots, a compliant trailing edge and aerodynamic drag. For all three insect mechanisms the pressure envelope sets the power of the muscular drive. They produce no respiratory flow.

## Body and routing

Two source slots feed up to four [resonators](../src/Resonator.cpp). The [routing code](../src/Ensemble.h) first finds the sources reaching each node, then walks back from the outlets to exclude inactive branches. A shared stage sums its inputs before response. A split sends a copy to each downstream stage. Each copy of a resonator has independent displacement and velocity. Source B strength is applied when a B-only branch first meets A or radiates at Out. This includes any locally generated mouth turbulence.

A tube uses its first three odd modes. A sac estimates a neck and volume resonance. The shell and wing plate have different flexural mode spacings. A melon represents a damped transmitting medium. A membrane changes tension under load. Size and damping affect frequency, decay and radiation. **Mouth** adds the full [moving oral and nasal tract](Articulation.md) with two local side branches. It exchanges a pressure estimate with the upstream organ. The rest of the graph carries waves in the direction of the arrows. This finite construction cannot represent arbitrary tissue attachments or a fully coupled network of material boundaries.

## Starting geometry for valves and mouths

The six starting geometries below are used by the profile mapping in [Ensemble.cpp](../src/Ensemble.cpp). Human has a separate set of proportions. Some profiles share a starting geometry. The controls change these proportions during synthesis.

## Measurements and modelling choices

Treat the six bodies as starting geometries. Only some dimensions have direct experimental anchors. Effective diameters, tissue stress, damping, aperture, leakage, losses, wall motion and performance mappings are design choices. The numeric precision of a control is independent of the uncertainty in an animal's dimensions.

| Body | Starting geometry | Evidence and limits |
| --- | --- | --- |
| Canid | 16 mm fold, 245 mm oral and 310 mm nasal paths | Design estimate for a sustained howl. |
| Cat | 7.5 mm fold, 90 mm oral path | A [domestic cat larynx study by Herbst and colleagues](https://orgprints.org/id/eprint/51824/1/herbst-etal-2023-CurrentBiology-Vol33-p1-6.pdf#page=5) shows this membranous fold length in a specimen. For the purring profile a pad parameter narrows the gap and increases damping. |
| Wapiti | 32 mm fold, 671 mm oral path | The [wapiti bugle study](https://www.researchgate.net/publication/301549397_Evidence_of_biphonation_and_source-filter_interactions_in_the_bugles_of_male_North_American_wapiti_Cervus_canadensis) informs the extended tract. This voice models the lower component. The [second, higher source](https://pubmed.ncbi.nlm.nih.gov/27103677/) needs a separate model. |
| Elephant | 90 mm fold, 700 mm oral path, 2,000 mm nasal path | The two pathway lengths draw on [Stoeger and colleagues' acoustic camera study](https://pmc.ncbi.nlm.nih.gov/articles/PMC3498347/). The 94 mm bore and 142 mm effective opening tune the model. |
| Sparrow | 1.8 mm labium, 36 mm trachea, 2.3 mm effective beak | [Riede and Suthers](https://pmc.ncbi.nlm.nih.gov/articles/PMC2826496/) used these acoustic tract lengths for white-throated sparrows. The 3.4 mm equivalent outlet is an estimate. Other small birds share this anatomy with individual motor and chamber settings. |
| Raven | 4.8 mm labium, 134 mm trachea, 9.2 mL chamber | An illustrative larger bird. The second side shares the chamber and pressure supply. Its interval and contribution are musical controls. |

### How a note starts

The reduced model draws on [avian frequency control](https://pmc.ncbi.nlm.nih.gov/articles/PMC3674193/) and [nonlinear birdsong dynamics](https://pmc.ncbi.nlm.nih.gov/articles/PMC3923535/). The animal geometry, performance controls and the current motor command determine the lung supply, fold tension, adduction and abduction. The pressure drop available across the folds falls as the mouth fills behind a closure.

[AnimalBody.cpp](../src/AnimalBody.cpp) estimates the unloaded frequency from `sqrt(stress / density) / (2 × vibrating length)` using 1,040 kg/m³ for tissue. Length and passive stress change with strain. The MIDI pitch determines the target effective tension, with a small pull toward the unloaded pitch at lower Pitch lock settings. This allows a player to take a small bird into the bass register.

[Biomechanics.inc](../src/Biomechanics.inc) represents each valve with a core mass and a compliant cover. Displacement is in units of nominal fold excursion. Each mass has a spring, inertia and damping. Pressure shifts the core's equilibrium and supplies energy through a velocity-dependent force. This term approximates the work of the mucosal wave over a cycle. Viscous loss rises with excursion. Contact compresses the margins and dissipates more energy during closing. The cover follows the core with its own inertia, so the two edges of the opening can move differently. An implicit midpoint step integrates each mass with the current forces and damping. A small tension correction uses measured intervals between peaks of the core displacement.

### Airflow and loading

The narrower margin limits the aperture. The solver integrates the open area of a tapered gap, including partial leakage during contact. Twin folds recruits a second valve sharing the pressure supply. Birds allow independent left and right tuning. For other profiles the second valve stays close in pitch to the first. The two openings contribute to a single effective area.

Flow through the aperture follows a Bernoulli pressure drop with a resistive load. Let `w` denote volume flow times acoustic impedance, `P` the available pressure in pascals and `h` an area-dependent conductance. The solver takes the positive root of `w = h × sqrt(P − w)`. A Reynolds number estimate controls stochastic jet turbulence. The turbulence vanishes when the slit closes or the pressure drop reaches zero.

A compliant side chamber stores energy and returns pressure to the slit. Its resonance moves with aperture, tongue and throat. The profile supplies a resting frequency. The beak aperture and chamber volume contribute a Helmholtz estimate in birds. Other profiles use a weighted oral and nasal path length to estimate quarter-wave loading. The model uses effective lengths for resonance and tract scaling, so it does not propagate a wave through the full length of an elephant's trunk.

At 32, 44.1 and 48 kHz the valve runs at 4×, 2× and 2× respectively with low-pass filtering before decimation. The varying volume flow can excite a connected [moving mouth](Articulation.md). The mouth propagates oral and nasal pressure waves and radiates the signal. The engine synthesises the excitation at run time. It reads no recorded audio, stored excitation cycles or field spectra.

### Scope

The mechanics are a musical approximation. The vowel and consonant commands express intended muscle recruitment. They do not model the neural control of speech. The mouth sends a pressure estimate to the source at the control rate. Airflow and acoustic propagation are reduced models with separate states. The output has no absolute sound pressure calibration. Each source is a small model of its mechanism. Tissue constants and dimensions are estimates, and the simulation does not resolve the full three-dimensional flow.
