// Individual organs on the dissection plate. All coordinates below describe
// surfaces in a local specimen frame. Leaders share the same projection,
// even when the musician looks into an outlet along its axis.
struct Marks
{
    V size, tension, pulse;
};

// Tubular fibres following a quadratic arc in the plane of the section.
// Sweep the cross-section normal to the curve so the radius holds through
// a bend. Small cords also serve as sutures, veins and wing ribs.
void cord(Ink ink, V a, V b, V c, float radius, float ends = .4f)
{
    surface(ink, radius > 6 ? 26 : 16, radius > 6 ? 14 : 7, std::floor(radius * 1.55f),
            [&](float t, float co, float si) -> V
            {
                float q = 1 - t;
                auto at = [&](float x, float y, float z) { return q * q * x + 2 * q * t * y + t * t * z; };
                float dx = q * (b.x - a.x) + t * (c.x - b.x);
                float dy = q * (b.y - a.y) + t * (c.y - b.y);
                float r = radius * std::lerp(ends, 1.f, cap(t));
                float k = r * co / std::sqrt(.0001f + dx * dx + dy * dy);
                return {at(a.x, b.x, c.x) - k * dy, at(a.y, b.y, c.y) + k * dx, at(a.z, b.z, c.z) + r * si};
            });
}

void connector(float x, float y, float radius)
{
    tube(Lumen, 3, 26, 23, [=](float t) -> Section { return {x - 28 + t * 56, y, 0, radius, radius}; });
    for (int i = -1; i <= 1; ++i)
        tube(Ring, 8, 28, -4,
             [=](float t) -> Section
             {
                 float r = radius + 2 + 6 * cap(t);
                 return {x + i * 19 + 19 * t - 9, y, 0, r, r};
             });
}

// A crescent of recirculating airway forms the back of a cut valve.
void airway(float x, float end, float radius, float lift)
{
    auto section = [&](float t) -> Section
    {
        float r = 25 + radius * arch(t);
        return {std::lerp(x, end, t), lift * arch(t), -9, r, r * .85f};
    };
    tube(Lumen, 42, 30, 57, section, pi, tau);
    breath(x, end,
           [&](float t) -> Section
           {
               auto a = section(t);
               a.height *= .23f;
               a.z = 3;
               return a;
           });
    for (int sign : {-1, 1})
        tube(Blood, 36, 18, 17,
             [&](float t) -> Section
             {
                 auto a = section(t);
                 a.y += sign * a.height;
                 a.z = 0;
                 a.height = 5 + cap(t) * 9;
                 a.halfWidth = 16;
                 return a;
             });
}

// Tension draws the ligament taut. Each valve has an independent moving
// free edge and a fixed attachment along the cartilage.
Marks larynx(float size, float tension, float pulse, float movement, float impact)
{
    const float l = 110 - 70 * size, r = 660 + 70 * size;
    const float margin = 3 + 31 * movement - 2 * impact;
    float apex = 363 + 60 * tension;
    airway(l, r, 48, 0);
    connector(l, 0, 29);
    connector(r, 0, 29);
    for (int s : {-1, 1})
    {
        float archY = s * (80 + 13 * size);
        cord(Ring, {l, 35.f * s, 0}, {385, archY * 2.05f, -15}, {r, 35.f * s, 0}, 13);
        cord(Flesh, {l + 15, 31.f * s, 18}, {385, archY * 1.84f, 18}, {r - 25, 32.f * s, 18}, 22);
        auto fold = [&](float t) -> Section
        {
            float x = std::lerp(l + 65, r - 65, t);
            float thickness = 1 + cap(t) * (29 + 8 * size - 9 * tension);
            float edge = margin + 27 * (1 - hill(x, apex, 150 + 115 * tension));
            return {x, s * (edge + thickness), 16, thickness, 23 * cap(t)};
        };
        tube(TongueRed, 48, 24, 45, fold);
        tube(Pearl, 43, 11, 11,
             [&](float t) -> Section
             {
                 auto a = fold(t);
                 a.y -= s * a.height;
                 a.z += 4;
                 a.height = a.halfWidth = 1 + 4 * cap(t);
                 return a;
             });
        // The arytenoids rock as pressure opens the glottis.
        float d = 30 + 20 * pulse + 13 * impact;
        oval(Bone, r - 83, s * d, 28, 37, 18, 16);
        cord(Ring, {r - 84, s * d, 27}, {r - 47, s * (d + 32), 24}, {r - 23, s * 36.f, 0}, 11);
        for (int j = 0; j < 4; ++j)
            cord(j == 0 ? Bone : Blood, {l + 45, s * 39.f, 22}, {apex, archY * (1.58f - .14f * j), 62},
                 {r - 83, s * d, 35}, 1.5f);
    }
    return {{l + 53, 39, 24}, {apex, -margin, 21}, {r - 83, 30 + 20 * pulse + 13 * impact, 28}};
}

Marks baleen(float size, float tension, float pulse, float movement, float impact)
{
    // Long U-shaped supporting cartilages cradle the fold opposite the
    // cushion. An expandable, closed pouch receives the displaced air.
    float end = 610 + 55 * size;
    float d = 9 + 29 * movement;
    float roof = -45 - 11 * impact;
    connector(54, 0, 29);
    airway(54, end, 37, -9);
    oval(Blood, end + 3, 4, -18, 91, 73, 53);
    float width = 77 + 25 * size;
    float height = 53 + 26 * pulse + 16 * movement;
    oval(Vein, end + 17, 7, 3, width, height, 58);
    for (int i = -4; i <= 4; ++i)
    {
        float phi = i * .31f;
        tube(i == 0 ? Bone : Pearl, 27, 7, 0,
             [&](float t) -> Section
             {
                 float x = end + 17 - width * std::cos(t * pi);
                 float r = .35f + 1.55f * cap(t);
                 return {x, 7 + (height + 1) * arch(t) * std::sin(phi), 3 + 59 * arch(t) * std::cos(phi), r,
                         r};
             });
    }
    tube(Pouch, 42, 26, 62,
         [&](float t) -> Section
         {
             float x = std::lerp(83.f, end - 29, t);
             float b = cap(t) * (25 + 18 * size);
             return {x, roof - 20 * arch(t) + 20 - 8 * t, -3, b, 42 * cap(t)};
         });
    cord(Bone, {87, -28, 21}, {311, -143, 22}, {end - 44, -37, 24}, 12);
    cord(Flesh, {92, -28, 12}, {340, 6 + 9 * impact, 15}, {end - 36, -32, 13}, 13);
    // Two limbs of the U wrap around the distal joint in the depth axis.
    for (int s : {-1, 1})
    {
        float span = s * 34.f;
        cord(Ring, {105, 30, span}, {300, 142, span}, {end, 28, 0}, 18);
        cord(Blood, {126, 27, span}, {350, 120 - 18 * tension, span}, {end - 12, 26, 0}, 17);
    }
    auto fold = [&](float t) -> Section
    {
        float b = 1 + cap(t) * (19 + 8 * size);
        float y = 27 + (d - 31) * arch(t) + 7 * std::sin(2 * pi * t) * (1 - tension);
        return {std::lerp(124.f, end - 14, t), y + b, 19, b, 24 * cap(t)};
    };
    tube(TongueRed, 49, 26, 47, fold);
    tube(Pearl, 41, 12, 16,
         [&](float t) -> Section
         {
             auto f = fold(t);
             f.y -= f.height;
             f.z += 5;
             f.height = f.halfWidth = 2 + 4 * cap(t);
             return f;
         });
    cord(Vein, {56, -26, -11}, {303, -168, -16}, {end + 3, -31, 4}, 13);
    return {{190, -60, 26}, {348, d, 31}, {end + 17, 8, 61}};
}

Marks nasal(float size, float tension, float pulse, float movement, float impact)
{
    // The phonic lips part between two rounded bursae. The lobed nasal
    // sacs encircle the duct which feeds the slit.
    float d = 5 + movement * 26;
    float x = 337 + 84 * tension;
    airway(129, 655, 24, 0);
    for (int s : {-1, 1})
    {
        float a = 102 + 49 * size;
        float h = 34 + 10 * size + 13 * movement;
        oval(Vein, 171, s * 46.f, -3, a, h, 46);
        for (int j = 0; j < 5; ++j)
        {
            float angle = .42f * (j - 2);
            tube(j == 2 ? Ring : Sky, 22, 6, 0,
                 [&](float t) -> Section
                 {
                     float r = .5f + cap(t);
                     return {171 - a * std::cos(t * pi), s * 46.f + arch(t) * h * std::sin(angle),
                             -3 + 46 * arch(t) * std::cos(angle), r, r};
                 });
        }
        oval(Blood, 563, s * 52.f, -3, 110, 43, 38);
        oval(Pouch, 629, s * 48.f, 11, 88 + 24 * pulse, 33 + 18 * impact, 38);
        cord(Ring, {251, s * 55.f, -10}, {438, s * 135.f, -9}, {581, s * 58.f, 12}, 9);
        cord(Flesh, {212, s * 40.f, 26}, {366, s * (71 + 23 * tension), 18}, {620, s * 44.f, 26}, 19);
        oval(TongueRed, x, s * (d + 28), 28, 90 - 31 * tension, 30, 23);
        oval(Pearl, x + 7, s * (d + 8), 36, 49 - 10 * tension, 9, 12);
        oval(Bone, x - 53, s * (d + 47), 37, 40 + 17 * size, 24, 17);
        cord(Blood, {144, s * 14.f, 43}, {x - 122, s * 34.f, 45}, {x, s * (d + 17), 43}, 8);
        cord(Vein, {x + 36, s * (d + 25), 38}, {573, s * 7.f, 38}, {685, s * 29.f, 41}, 9);
    }
    return {{145, 46, 43}, {x, -d - 3, 42}, {617, 51, 48}};
}

// A hinged wing with a cambered section, tapering tip and veins which
// follow the skin. The distal end twists with the stroke.
void wing(float x, float y, float z, float reach, float rise, float width, float twist, Ink pigment)
{
    auto at = [&](float t, float chord) -> V
    {
        float span = cap(t) * (.73f + .49f * t);
        float flex = twist * std::sin(t * pi * .77f);
        return {x + reach * t, y + rise * t + width * span * (chord + .13f * arch(t)) + 5 * flex * arch(t),
                z + span * (15 * (1 - chord * chord) + width * flex * chord) + twist * t * 54};
    };
    surface(pigment, 47, 28, 36,
            [&](float t, float co, float si) -> V
            {
                auto v = at(t, co);
                v.z += 3.5f * si;
                return v;
            });
    auto rib = [&](float t, int j)
    { return at(t, -1 + j * .4f + (j == 0 || j == 5 ? 0.f : .1f * arch(t) * std::sin(2 * j + 6 * t))); };
    for (int j = 0; j < 6; ++j)
        tube(j == 0 || j == 5 ? Moss : Horn, 44, 6, 0,
             [&](float t) -> Section
             {
                 auto v = rib(reach < 0 ? 1 - t : t, j);
                 float r = .55f + (j == 0 ? 4.6f : 2.6f) * (1 - .61f * t);
                 return {v.x, v.y, v.z + 3.75f, r, r * 1.4f};
             });
    for (int j = 1; j < 9; ++j)
        for (int k = 0; k < 5; ++k)
        {
            float t = .098f * j + .034f * (k % 2);
            auto a = rib(t, k), c = rib(t + .043f, k + 1);
            V b{.5f * (a.x + c.x) + 3 * std::sin(2.f * j + k), .5f * (a.y + c.y), .5f * (a.z + c.z) + 7};
            a.z += 4;
            c.z += 4;
            cord(Moss, a, b, c, 1.1f, .95f);
        }
}

Marks fileAndScraper(float size, float tension, float pulse, float movement, float impact)
{
    // A moving scraper passes over a serrated rail along the wing vein.
    float span = 312 + 128 * size;
    float start = 338 - .58f * span;
    float x = 327 + movement * .36f * span;
    float depth = 18 - 7 * impact;
    float endY = -54 - 21 * tension;
    wing(63, 46, -11, 618, 21, 41, .17f, Chitin);
    oval(Moss, 105, 48, 18, 53, 30, 19);
    cord(Blood, {103, 44, 31}, {322, 99, 51}, {638, 56, 10}, 13);
    cord(Horn, {78, 38, 18}, {375, 49, 18}, {662, 46, 23}, 19);
    int count = 20 + int(20 * pulse);
    for (int i = 0; i < count; ++i)
    {
        float t = i / float(count - 1);
        float a = start + span * t;
        float r = span / count * .39f;
        cord(i % 5 == 0 ? Pearl : Bone, {a, 27 + 5 * t, 28}, {a, 12, 30}, {a - 8, 2 + 7 * t, 30}, r, .61f);
    }
    wing(701, endY, -11, x - 689, 23, 33, -.24f, Honey);
    cord(Moss, {714, endY, 5}, {540, endY + 50, 18}, {x, -depth, 34}, 14);
    cord(Horn, {710, endY - 6, 21}, {586, endY + 29, 37}, {x, -depth - 7, 48}, 6);
    oval(Horn, 697, endY, 21, 35, 27, 23);
    oval(Bone, 695, endY, 41, 18, 18, 9);
    oval(Moss, 697, endY, 47, 9, 9, 5);
    cord(Pearl, {x + 13, -depth - 7, 39}, {x - 17, -depth * 1.3f, 42}, {x - 5, 3 + impact * 6, 40}, 13, .14f);
    return {{start + 24, 24, 28}, {x + 14, -depth - 3, 42}, {697, endY, 47}};
}

Marks tymbal(float size, float tension, float pulse, float movement, float impact)
{
    // Corrugated cuticle buckles from one side under the muscle's pull.
    float left = 148 - 62 * size;
    float span = 344 + 79 * size;
    int count = tymbalRibs(size);
    float height = 76 + 19 * tension;
    float pull = movement * 16 + impact * 19;
    oval(Moss, left + span * .5f, 0, -17, span * .58f, height + 6, 54);
    oval(Chitin, left + span * .5f, 0, 14, span * .54f, height, 35);
    for (int j = 0; j < count; ++j)
    {
        float t = (j + .5f) / count;
        float d = height * (.28f + .65f * cap(t));
        float x = left + span * t;
        float bend = 22 - pull * hill(t, unit(.24f + .48f * movement), .52f);
        float r = span / count * .28f;
        cord(Horn, {x, -d, 27}, {x - bend, 0, 100 - pull}, {x, d, 27}, r);
        cord(Pearl, {x - 1, -d, 35}, {x - bend - 3, 0, 115 - pull}, {x - 1, d, 35}, r * .25f);
    }
    float root = left + span - 44 + 22 * pulse + pull * .5f;
    oval(Bone, root, 0, 61, 32, 29, 19);
    cord(Blood, {root, 0, 51}, {608, 25, 44}, {735, 10, -6}, 26);
    for (int s : {-1, 1})
    {
        cord(Moss, {root - 48, s * 72.f, 4}, {583, s * 97.f, 1}, {737, s * 22.f, -6}, 14);
        cord(TongueRed, {root, s * 3.f, 57}, {624, s * (65 - 12 * tension), 20}, {725, s * 21.f, 13}, 22);
        cord(Pearl, {root, s * 8.f, 72}, {629, s * 65.f, 44}, {718, s * 20.f, 32}, 3);
    }
    oval(Horn, 722, 0, 14, 32, 50, 26);
    return {{left + 28, 16, 54}, {left + span * .56f, -42, 61}, {root, 0, 64}};
}

Marks wings(float size, float tension, float pulse, float movement, float impact)
{
    float reach = 244 + 84 * size;
    float rise = -35 + 77 * movement;
    oval(Moss, 385, 4, -16, 81, 84, 48);
    for (int s : {-1, 1})
    {
        float x = 385 + s * 51.f;
        float y = 13 + 8 * impact;
        wing(x, y + 18, -18, s * reach * .76f, 28 + rise * .38f, 35, .45f * movement, Honey);
        wing(x, y, 6, s * reach, rise, 43 - 11 * tension, movement * .64f, Chitin);
        oval(Horn, x, 0, 29, 28, 39, 27);
        oval(Bone, x, y - 18, 52, 18, 12, 9);
        cord(TongueRed, {x, y - 18, 56}, {x, 38, 57}, {385, 72, 37}, 17);
        cord(Pearl, {x, y - 18, 62}, {x, 38, 74}, {385, 72, 39}, 2.5f);
    }
    for (int i = 0; i < 5; ++i)
        oval(i == 0 ? Chitin : Moss, 385, -57 + 25 * i, 44, 32 - 2 * i, 20, 17 + 4 * pulse);
    return {{334 - reach * .79f, 13 + rise * .79f, 12}, {385, -46, 48}, {436, 3 + 8 * impact, 53}};
}

void sourcePlate(int index)
{
    centre = 385;
    int id = SourceA + index * 4;
    float size = patch[id + 1], tension = patch[id + 2], pulse = patch[id + 3];
    // Display the measured envelope on a slowed stroke. This avoids
    // aliasing a rapid wing beat or a fold oscillating at audio rate.
    float excursion = unit(view.movement[index]), impact = unit(view.impact[index]);
    float stroke = excursion * std::sin(view.elapsed * tau * (1.3f + 2.25f * pulse));
    float opening = .8f * excursion + .2f * stroke;
    Marks a{};
    switch (static_cast<Organ>(int(patch[id])))
    {
    case Organ::Off:
        connector(200, 0, 45);
        connector(570, 0, 45);
        a = {{200, 0, 42}, {385, 0, 0}, {570, 0, 42}};
        break;
    case Organ::Larynx:
        a = larynx(size, tension, pulse, opening, impact);
        break;
    case Organ::Syrinx:
    {
        float left = 197 - 107 * size;
        trachea(23, left + 12);
        syrinx(left, 750, .81f + .21f * size, opening, impact, tension, pulse);
        a = {points[Length], points[Stretch], points[Air]};
        break;
    }
    case Organ::Baleen:
        a = baleen(size, tension, pulse, opening, impact);
        break;
    case Organ::Nasal:
        a = nasal(size, tension, pulse, opening, impact);
        break;
    case Organ::File:
        a = fileAndScraper(size, tension, pulse, stroke, impact);
        break;
    case Organ::Tymbal:
        a = tymbal(size, tension, pulse, opening, impact);
        break;
    case Organ::Wing:
        a = wings(size, tension, pulse, stroke, impact);
        break;
    }
    points[id + 1] = a.size;
    points[id + 2] = a.tension;
    points[id + 3] = a.pulse;
}

// The chamber receives the measured amplitude of its own branch of
// the network, so a disconnected stage remains still.
void chamberPlate(int index)
{
    const int id = Stage1 + index * 4;
    float size = patch[id + 2], damping = patch[id + 3];
    float energy = unit(view.vibration[index]);
    float flex = (1 - .72f * damping) * energy;
    float motion = flex * std::sin(view.elapsed * tau * (2.6f - 1.2f * size));
    centre = 385;
    float span = 213 + 121 * size;
    float h = 67 + 20 * size + 8 * motion;
    float left = centre - span, right = centre + span;
    V scaleMark{left + 97, 5, 31}, dragMark{right - 74, 0, 25};
    switch (static_cast<Chamber>(int(patch[id])))
    {
    case Chamber::Bypass:
        tube(Ring, 10, 28, 28, [&](float t) -> Section { return {200 + 370 * t, 0, 0, 26, 26}; });
        connector(200, 0, 33);
        connector(570, 0, 33);
        break;
    case Chamber::Tube:
    {
        auto shape = [&](float t) -> Section
        {
            float r = 29 + 32 * t * t + motion * 11 * arch(t);
            return {left + 2 * span * t, 33 * std::sin(t * tau), 0, r, r};
        };
        tube(Lumen, 50, 26, 53, shape, pi, tau);
        for (int s : {-1, 1})
            tube(Flesh, 45, 12, 14,
                 [&](float t) -> Section
                 {
                     auto q = shape(t);
                     q.y += s * q.height;
                     q.height = q.halfWidth = 5 + 12 * damping;
                     return q;
                 });
        for (int j = 0; j < 24; ++j)
            tube(
                Ring, 7, 24, -4,
                [&](float t) -> Section
                {
                    auto q = shape((j + t) / 24);
                    q.height += 5 + 10 * damping + 5 * cap(t);
                    q.halfWidth = q.height;
                    return q;
                },
                2.04f, tau + 1.1f);
        auto a = shape(.13f), b = shape(.83f);
        scaleMark = {a.x, a.y + a.height, 22};
        dragMark = {b.x, b.y - b.height, 22};
        break;
    }
    case Chamber::Sac:
        airway(58, 325 - 110 * size, 11, 0);
        connector(68, 0, 33);
        oval(Pouch, 444, 0, -5, 165 + 110 * size + 16 * energy, h + 11 * energy, 73);
        for (int j = -5; j <= 5; ++j)
            tube(j == 0  ? Vein
                 : j % 2 ? Ring
                         : Flesh,
                 43, 7, 0,
                 [&](float t) -> Section
                 {
                     float phi = j * .266f + .09f * std::sin(8 * t + j * .95f);
                     float r = 1 + cap(t) * (2 + 3 * damping);
                     return {444 - (165 + 110 * size + 16 * energy) * std::cos(pi * t),
                             (h + 11 * energy) * std::sin(phi) * arch(t), -5 + 73 * arch(t) * std::cos(phi),
                             r, r};
                 });
        scaleMark = {300, -31, 31};
        dragMark = {569, 26, 57};
        break;
    case Chamber::Shell:
        // Overlapping chitinous plates fixed to a flexible joint.
        oval(Blood, 385, 0, -11, span, h, 61);
        for (int j = 0; j < 8; ++j)
            tube(j % 2 ? Chitin : Moss, 18, 32, -16,
                 [&](float t) -> Section
                 {
                     float q = (j + t * 1.25f) / 8.25f;
                     float r = (.12f + .88f * cap(q)) * (h + 5 + 16 * cap(t) + 6 * std::sin(pi * q) * motion);
                     return {left + 2 * span * q, 10 * arch(q), 0, r, r * .81f};
                 });
        // Follow the dorsal shells all the way to the tapered ends.
        tube(Horn, 74, 10, 10,
             [&](float t) -> Section
             {
                 float r = 1 + (3 + 10 * damping) * cap(t);
                 float arc = (.12f + .88f * cap(t)) * (h + 21 + 6 * arch(t) * motion);
                 return {left + 2 * span * t, 10 * arch(t), .81f * arc, r, r * 1.1f};
             });
        break;
    case Chamber::Plate:
        // A fan of struts stiffens the radiating wing.
        wing(left, 18, 0, 2 * span, -18, h, .24f * motion, Honey);
        oval(Moss, left + 2, 18, 16, 22 + 14 * damping, 39, 32);
        cord(Horn, {left, 18, 14}, {385, -58, 36}, {right - 20, -17, 13}, 4 + 7 * damping);
        break;
    case Chamber::Melon:
        // Concentric layers through a graded fatty sound lens.
        for (int j = 0; j < 5; ++j)
        {
            float width = span * (1 - .14f * j);
            float yScale = h * (1 - .18f * j) + 7;
            auto pigment = std::array{Vein, Ring, Bone, Horn, Pouch}[j];
            tube(
                pigment, 46, 31, 50,
                [&](float t) -> Section
                {
                    float q = cap(t) * (.64f + .71f * t);
                    return {385 + 16 * j + width * (2 * t - 1), -13 * arch(t), float(j) * 5, q * yScale + 1,
                            q * 69};
                },
                pi, j == 4 ? 3 * pi : tau);
            for (int s : {-1, 1})
                tube(pigment, 45, 9, 11,
                     [&](float t) -> Section
                     {
                         float q = cap(t) * (.64f + .71f * t);
                         float r = .5f + (4 + 5 * damping) * q;
                         return {385 + 16 * j + width * (2 * t - 1), -13 * arch(t) + s * q * yScale,
                                 float(j) * 5, r, r};
                     });
        }
        scaleMark = {left + 116, -45, 22};
        dragMark = {right - 86, 44, 26};
        break;
    case Chamber::Mouth:
    {
        float end = 453 + 134 * size;
        mouth(end);
        trachea(end - 18, 709);
        connector(708, 0, 26 + 11 * damping + 5 * motion);
        scaleMark = points[Tongue];
        dragMark = {708, -25, 8};
        break;
    }
    case Chamber::Membrane:
    {
        float displacement = motion * 62;
        surface(
            TongueRed, 34, 60, -45, [&](float t, float co, float si) -> V
            { return {385 + span * co * t, h * si * t, displacement * arch((1 - t) * .5f) - 4 * t * t}; });
        for (int j = 0; j < 24; ++j)
        {
            float angle = j * tau / 24;
            float dx = span * std::cos(angle), dy = h * std::sin(angle);
            cord(j % 3 ? Pouch : Bone, {385, 0, displacement + 2},
                 {385 + .5f * dx, .5f * dy, displacement + 8}, {385 + dx, dy, 0}, 2);
        }
        surface(Ring, 72, 15, 18,
                [&](float t, float co, float si) -> V
                {
                    float r = 10 + 13 * damping;
                    return {385 + (span + r * co) * std::cos(t * tau), (h + r * co) * std::sin(t * tau),
                            r * si};
                });
        oval(Bone, 385, 0, displacement, 23, 16, 13);
        scaleMark = {left, 0, 8};
        dragMark = {right, 0, 8};
        break;
    }
    }
    points[id + 2] = scaleMark;
    points[id + 3] = dragMark;
}
