// Included in AnimalBody.cpp. Parameters, time constants and reduced equations
// are documented in docs/Biomechanics.md. No stored waveforms or phase driver.
void Tissue::Fold::tune(float note, float dt, float initial, bool reset, float lock) noexcept
{
    if (reset)
        *this = {};
    if (target > 0 && std::abs(note - target) > .08f * target)
    {
        measured = phaseTime = 0;
        servo = 1;
    }
    target = note;
    step = 2 * pi * note * initial * (1 + lock * (servo - 1)) * dt;
}

void Tissue::set(Anatomy& g, float frame, float dt, float note, float closure, float gape, bool start,
                 bool first) noexcept
{
    if (start)
        *this = {};
    bird = g.bird;
    const Muscles& m = g.muscles;
    // Recruitment and release are slower in the mammalian tensioner and
    // abductor than in the adductors. Birds can gate each bronchus rapidly.
    auto follow = [&](float& value, float aim, float ms)
    {
        float tau = ms * (aim < value ? .00125f : .001f);
        value += (start ? 1 : 1 - std::exp(-frame / tau)) * (aim - value);
    };
    follow(drive.blend, m.blend, 5);
    if (start && !first)
        drive.blend = 0;
    if (std::abs(m.blend - drive.blend) < .0001f)
        drive.blend = m.blend;
    follow(drive.stretch, m.stretch, bird ? 3.5f : 34.f);
    follow(drive.body, m.body, bird ? 3.5f : 14.f);
    follow(drive.rotation, m.rotation, bird ? 2.2f : 15.f);
    follow(drive.adduction, m.adduction, bird ? 2.2f : 16.f);
    follow(drive.abduction, m.abduction, bird ? 2.6f : 32.f);
    follow(drive.opposite, m.opposite, bird ? 2.6f : 23.f);
    follow(drive.hyoid, m.hyoid, bird ? 14.f : 53.f);
    follow(drive.tongue, m.tongue, bird ? 9.f : 31.f);
    follow(drive.throat, m.throat, bird ? 12.f : 37.f);
    follow(drive.shear, m.shear, 9);
    follow(drive.variation, m.variation, 24);
    const auto& d = drive;
    float ct = d.stretch - .42f, ta = d.body - .4f, lca = d.rotation - .48f;
    float ia = d.adduction - .46f, pca = d.abduction - .15f;
    float lift = d.hyoid - .5f;
    // The longitudinal muscle shortens and thickens the body while the
    // cricothyroid stretches it. A simple stress law stiffens with strain.
    float strain = bird ? .26f * ct : (.30f + .09f * lca) * ct - .15f * ta + .035f * lift;
    float stretch = 1 + strain;
    elongation = stretch;
    lengthMM = g.fold * stretch;
    float passive = std::exp(6.5f * strain);
    float forceLength = 1 - 3.f * strain * strain;
    float stressRatio = passive + (bird ? 0 : .48f * ta * forceLength);
    equilibriumHz = note * std::sqrt(std::max(.15f, stressRatio)) / stretch;
    float servoWeight = g.lock;
    float fundamental = equilibriumHz + servoWeight * (note - equilibriumHz);
    fundamental *= 1 + .026f * d.variation * pitchNoise;
    float offset = g.gap / ((bird ? .023f : .018f) * g.fold) - .36f * g.motion * closure;
    offset += .016f * d.variation * imbalance;
    float asymmetry = bird ? 0 : d.opposite - .5f;
    float upper = std::min(.34f / dt, .39f / (frame / 16));
    fundamental = std::clamp(fundamental, 8.f, upper);
    float right = bird ? fundamental * std::exp2(g.interval / 12 + .65f * (ta - ct))
                       : fundamental * (1 + .29f * asymmetry);
    right = std::clamp(right, 8.f, upper);
    steps = std::clamp(int(std::ceil(2 * pi * std::max(fundamental, right) * dt / .19f)), 1, 14);
    sampleTime = dt;
    subTime = dt / steps;
    pads = bird ? 0 : g.pads;
    body = bird ? .4f : d.body;
    coupling = .08f + .24f * d.shear;
    damping = .045f + .14f * g.damping;
    stiffness = .9f + .25f * body;
    mixRight = bird ? g.twin : 0;
    for (int k : {0, 1})
    {
        auto& f = side[k];
        // Convert the desired fundamental to the unloaded spring rate.
        // Calibrated on the coupled first mode, including motion of the core.
        f.tune(k ? right : fundamental, subTime, bird ? .83f : .79f + .02f * pads, start, g.lock);
        if (bird)
        {
            float adduct = k ? ia : lca;
            float abduct = k ? d.opposite - .15f : pca;
            f.front = offset - .88f * adduct + 1.16f * abduct;
            f.rear = offset - 1.04f * adduct + 1.55f * abduct;
        }
        else
        {
            // Membranous closure and posterior chink have different drivers.
            f.front = offset - .94f * ta - .16f * lca + .38f * pca;
            f.rear = offset - .18f * ta - .67f * lca - .57f * ia + 1.9f * pca;
        }
    }
    // Convert pressure to dimensionless force by dividing p*faceArea by
    // tissueDensity * effectiveDepth * faceArea * excursion * omega^2.
    float depth = (.18f + .10f * body) * g.fold / std::sqrt(stretch);
    float excursion = g.fold * (bird ? .023f : .018f);
    float omega = 2 * pi * g.naturalHz();
    pressureScale =
        1 / std::clamp(1.e-6f * tissueDensity * depth * excursion * omega * omega, 1450.f, 3400.f);
    scaleArea = 2 * lengthMM * excursion;
    meterRate = 1 - std::exp(-dt * 75);
    valveRate = 1 - std::exp(-dt * (bird ? 18000 : 6200));
    bronchus = 1 - std::exp(-dt * (bird ? 1350 : 390));
    g.muscles = drive;
    float motion = d.blend * g.motion * (gape - .5f);
    g.muscles.tongue = std::clamp(d.tongue - .13f * motion, 0.f, 1.f);
    g.muscles.throat = std::clamp(d.throat - .15f * motion, 0.f, 1.f);
    if (bird)
    {
        g.volume *= std::exp(-1.1f * d.blend * lift);
        g.outlet *= std::exp(-.68f * d.blend * (g.muscles.tongue - .5f));
    }
    else
    {
        float shift = d.blend * lift * .18f * std::min(g.length, g.nose);
        g.length -= shift;
        g.nose -= shift;
    }
}

// Integrate the positive and overlapping parts of a wedge analytically.
// A partly closed valve can still leak at its posterior end.
Tissue::Slit Tissue::measure(float lo, float hi, float front, float rear) const noexcept
{
    float a = std::min(front, rear), b = std::max(front, rear), width = b - a;
    auto area = [&](float x)
    {
        if (x + a >= 0)
            return x + .5f * (a + b);
        if (x + b <= 0)
            return 0.f;
        return .5f * (x + b) * (x + b) / width;
    };
    float l = area(lo), h = area(hi), mid = .5f * (a + b);
    float closed = std::clamp(-(a + std::min(lo, hi)) / std::max(1.e-5f, width), 0.f, 1.f);
    return {l, h, std::max(0.f, l - lo - mid), std::max(0.f, h - hi - mid), closed};
}

void Tissue::Fold::move(float load, float push, float stopL, float stopU, float noise,
                        const Tissue& t) noexcept
{
    // Each margin has its own inertia. Opposed margins exert a compressive
    // penalty on contact, with extra dissipation only while approaching.
    auto collision = [](float penetration, float v)
    { return penetration > 0 ? penetration * (2.9f + .54f * penetration) - .42f * std::min(v, 0.f) : 0.f; };
    float shear = t.coupling * (upper - lower);
    float base = .24f * (lower - core), tip = .14f * (upper - core);
    float accL =
        load + push + shear - base - lower * (1.15f + .10f * lower * lower) + collision(stopL, vl) + noise;
    float accU = push - (shear + tip) * 2 - upper * (.60f + .10f * upper * upper) + collision(stopU, vu);
    float accC = .40f * (base + tip) - t.stiffness * core;
    float damp = t.damping + .08f * (lower * lower + upper * upper);
    float old = vl;
    vl = (vl + step * accL) / (1 + step * damp);
    vu = (vu + step * accU) / (1 + step * damp);
    vc = (vc + step * accC) / (1 + step * .23f);
    lower = std::clamp(lower + step * vl, -3.f, 3.f);
    upper = std::clamp(upper + step * vu, -3.f, 3.f);
    core = std::clamp(core + step * vc, -2.f, 2.f);
    phaseTime += t.subTime;
    if (old > 0 && vl <= 0 && lower > .015f)
    {
        float extra = t.subTime * (-vl) / (old - vl);
        float period = phaseTime - extra;
        if (period * target > .65f && period * target < 1.55f)
        {
            float f = 1.f / period;
            measured += (measured > 0 ? .32f : 1.f) * (f - measured);
            servo = std::clamp(servo * (1 + .31f * (target / f - 1)), .65f, 1.42f);
        }
        if (period * target > .65f)
            phaseTime = extra;
    }
    if (phaseTime * target > 2.4f)
    {
        measured = 0;
        phaseTime = 0;
    }
}

float Tissue::tick(float pressure, float back, float noise, float slit) noexcept
{
    imbalance += sampleTime * 235 * (noise * 13 - imbalance);
    pitchNoise += sampleTime * 43 * (imbalance - pitchNoise);
    airSupply += bronchus * (pressure - airSupply);
    float drivePressure = std::max(0.f, pressure - .14f * reservoir);
    float ratio = std::min(1.45f, drivePressure * pressureScale);
    float push = std::clamp(.18f * back * pressureScale, -.14f, .14f);
    float jitter = (.00015f + .002f * drive.variation) * ratio * noise;
    float area = 0, closed = 0;
    for (int i = 0; i < steps; ++i)
    {
        auto& l = side[0];
        auto& r = side[1];
        // Flow separates at the narrowest margin. In a diverging channel
        // the lower edge sees little pressure. The phase difference between
        // the two margins supplies positive work over an opening cycle.
        auto force = [&](Slit s)
        {
            float q = s.opening() / std::max(.0001f, s.lower);
            // A wide channel loses the attached jet and its pressure
            // recovery. Full abduction lets air pass without singing.
            float separation = std::max(0.f, s.opening() - .84f);
            return ratio * (1 - q * q) / (1 + 5.f * separation * separation);
        };
        if (bird)
        {
            auto a = measure(l.lower, l.upper, l.front, l.rear);
            auto b = measure(r.lower, r.upper, r.front, r.rear);
            l.move(force(a), push, a.lowContact, a.highContact, jitter, *this);
            r.move(force(b), push, b.lowContact, b.highContact, -jitter, *this);
            area += a.opening() + mixRight * (b.opening() - a.opening());
            closed += a.closed + mixRight * (b.closed - a.closed);
        }
        else
        {
            auto s = measure(.5f * (l.lower + r.lower), .5f * (l.upper + r.upper), l.front, l.rear);
            float p = force(s);
            l.move(p, push, s.lowContact, s.highContact, jitter, *this);
            r.move(p, push, s.lowContact, s.highContact, -jitter, *this);
            area += s.opening();
            closed += s.closed;
        }
    }
    area /= steps;
    // Compliant pads leave a narrow effective slit only at maximum lift.
    if (pads > 0)
    {
        // At low pressure the pads deform less. Vary the closing
        // offset with the slow supply rather than instantaneous feedback.
        float overlap = .74f + .245f * std::clamp((airSupply - 450) / 350.f, 0.f, 1.f);
        float lift = std::max(0.f, area - overlap * pads * pads);
        area += pads * (3.f * lift - area);
        closed += pads * ((lift <= 0 ? steps : 0.f) - closed);
    }
    meanArea += meterRate * (scaleArea * area - meanArea);
    meanContact += meterRate * (closed / steps - meanContact);
    float h = slit * area * elongation;
    float flux = h > 0 ? 2 * drivePressure * h / (std::sqrt(h * h + 4 * drivePressure) + h) : 0;
    flowLoad += valveRate * (flux - flowLoad);
    reservoir += bronchus * (flowLoad - reservoir);
    return flowLoad;
}
