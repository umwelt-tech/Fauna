// Included in AnimalBody.cpp. The state is displacement (x) and velocity
// divided by unloaded angular frequency (v). Integrate x'' + D x' + x = F
// at the implicit midpoint in normalised time. Pre-warp the unloaded spring
// so that the chosen pitch does not depend on host rate or oversampling.
void AnimalBody::Mass::tune(float hz, float dt) noexcept
{
    q = std::tan(pi * std::min(.38f, hz * dt));
}
void AnimalBody::Mass::move(float force, float damping) noexcept
{
    const float midpoint = (v + q * (force - x)) / (1 + q * (q + damping));
    x += 2 * q * midpoint;
    v = 2 * midpoint - v;
}

void AnimalBody::Valve::tune(float note, float ratio, float dt) noexcept
{
    if (std::abs(target - note) > .1f * target)
    {
        servo = 1;
        time = measured = 0;
    }
    target = note;
    body.tune(note * servo, dt);
    cover.tune(note * servo * ratio, dt);
}

float AnimalBody::Valve::open(float drop, float random, const AnimalBody& t) noexcept
{
    // Reduced aeroelastic force. Pressure moves the equilibrium outward.
    // A travelling mucosal wave supplies positive work in proportion to
    // pressure and velocity. At large excursions, viscous losses dominate.
    // The free mass damps to rest without air or adductor recruitment.
    const float load = drop / (drop + 280.f);
    const float bias = .18f * load;
    const float stretch = body.x - bias;
    const float energy = stretch * stretch + body.v * body.v;
    const float work = t.gain * load;
    const float damping = t.loss - work + t.drag * energy;
    const float overlap = std::max(0.f, -t.gap - body.x);
    const float contact = overlap * (.026f - .052f * std::min(0.f, body.v));
    const float previous = body.v;
    body.move(bias + contact + t.jitter * load * random, damping);
    // Cover mass is dragged by the core and deforms on collision. This
    // upper margin lags the lower one, changing the flow cutoff dynamically.
    const float deformation = std::max(0.f, -t.gap - cover.x);
    cover.move(body.x + (.44f - .29f * t.compliance) * deformation, 1.23f);

    // Muscle tension feedback is based on measured turning points. No
    // phase clock or replacement tone participates in the feedback loop.
    time += t.dt;
    if (previous > 0 && body.v <= 0 && body.x > bias + .03f)
    {
        const float extra = t.dt * (-body.v) / (previous - body.v);
        const float period = time - extra;
        if (period * target > .75f && period * target < 1.25f)
        {
            float f = 1 / period;
            measured += (measured > 0 ? .28f : 1.f) * (f - measured);
            servo = std::clamp(servo * (1 + .23f * (period * target - 1)), .96f, 1.04f);
        }
        time = extra;
    }
    if (time * target > 2)
        measured = time = 0;

    // Flow separates at the narrower edge. Integrate the positive part
    // of a linearly tapered slit, including partial posterior leakage.
    float aperture = t.gap + std::min(body.x, cover.x);
    if (aperture >= t.wedge)
        return aperture;
    float height = std::max(0.f, aperture + t.wedge);
    return height * height / (4 * t.wedge);
}
