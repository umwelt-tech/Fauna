# Animal anatomy

The six starting geometries below are used by the profile mapping in [Ensemble.cpp](../src/Ensemble.cpp). Human has a separate set of proportions. Some profiles share a starting geometry. The controls change these proportions during synthesis.

## Measurements and modelling choices

Treat the six bodies as starting geometries. Only some dimensions have direct experimental anchors. Effective diameters, tissue stress, damping, aperture, leakage, losses, wall motion and performance mappings are design choices. The numeric precision of a control is independent of the uncertainty in an animal's dimensions.

| Body | Starting geometry | Evidence and limits |
| --- | --- | --- |
| Canid | 16 mm fold, 245 mm oral and 310 mm nasal paths | Design estimate for a sustained howl. |
| Cat | 7.5 mm fold, 90 mm oral path | A [domestic cat larynx study by Herbst and colleagues](https://orgprints.org/id/eprint/51824/1/herbst-etal-2023-CurrentBiology-Vol33-p1-6.pdf#page=5) shows this membranous fold length in a specimen. Specialised tissue pads for purring are outside this model. |
| Wapiti | 32 mm fold, 671 mm oral path | The [wapiti bugle study](https://www.researchgate.net/publication/301549397_Evidence_of_biphonation_and_source-filter_interactions_in_the_bugles_of_male_North_American_wapiti_Cervus_canadensis) informs the extended tract. This voice models the lower component. The [second, higher source](https://pubmed.ncbi.nlm.nih.gov/27103677/) needs a separate model. |
| Elephant | 90 mm fold, 700 mm oral path, 2,000 mm nasal path | The two pathways and calibration targets follow [Stoeger and colleagues' acoustic camera study](https://pmc.ncbi.nlm.nih.gov/articles/PMC3498347/). The 94 mm bore and 142 mm effective opening tune the model. |
| Sparrow | 1.8 mm labium, 36 mm trachea, 2.3 mm effective beak | [Riede and Suthers](https://pmc.ncbi.nlm.nih.gov/articles/PMC2826496/) used these acoustic tract lengths for white-throated sparrows. The 3.4 mm equivalent outlet is an estimate. The performance comes from the synth's Crowned Sparrow gesture. |
| Raven | 4.8 mm labium, 134 mm trachea, 9.2 mL chamber | An illustrative larger bird. The second side shares the chamber and pressure supply. Its interval and contribution are musical controls. |

### What the solver calculates

The reduced model draws on [avian frequency control](https://pmc.ncbi.nlm.nih.gov/articles/PMC3674193/) and [nonlinear birdsong dynamics](https://pmc.ncbi.nlm.nih.gov/articles/PMC3923535/). A pressure-driven Hopf oscillator represents a tissue mode, with a second independently tuned mode in the syrinx. With zero pad loading and SI units, free pitch follows `sqrt(stress / density) / (2 × vibrating length)` using 1,040 kg/m³ for tissue. This string approximation omits layered tissue, active muscle mechanics and individual vocal fold modes. The MIDI setting can deliberately take an instrument beyond an animal's natural range.

A delayed margin limits the instantaneous opening. The solver takes the positive root of the Bernoulli flow equation including acoustic loading. Reflected pressure modifies the next pressure drop. Mammals use fractional-delay travelling waves with a shared segment set to 35% of the shorter path, a three-way area junction and two lossy outlets. For birds a tracheal delay feeds a compliant chamber and a beak air mass integrated at the step midpoint. The isolated cavity estimate is `c / (2π) × sqrt(outlet area / (volume × beak length))`, with c = 350 m/s. The complete tract shifts these peaks.

At 32, 44.1 and 48 kHz, the solver runs at 4×, 2× and 2× respectively and filters before decimation. Continuous dimensions are smoothed. The far-field output approximates radiation with a diameter-dependent differentiator, a low-frequency component and musical level compensation. The audio level has no calibration in absolute sound pressure units. Real tissue collision, tongue contours, complex nasal cavities, spatial propagation and three-dimensional airflow would require more detailed models.
