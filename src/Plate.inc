// Longitudinal sections through a shared vocal apparatus. All positions,
// including the leaders that Sculpt draws, pass through the same camera.
// The section plane stays attached to the anatomy as the reader rotates it.
struct Plate
{
    PointF anchors[N]{};

  private:
    struct V
    {
        float x, y, z;
        V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
        V cross(V b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    };
    enum Ink
    {
        Horn,
        Bone,
        Ring,
        Flesh,
        TongueRed,
        Blood,
        Lumen,
        Vein,
        Pouch,
        Pearl,
        Sky,
        Chitin,
        Moss,
        Honey,
        count
    };
    struct Wash
    {
        unsigned shade, base, sun;
    };
    static constexpr Wash colours[count] = {
        {0x522817, 0xd58f38, 0xffe4a5}, {0x70401e, 0xe9bf82, 0xfff0c5}, {0x523729, 0xc7b696, 0xfff2da},
        {0x682119, 0xc05439, 0xffba87}, {0x711b22, 0xd56656, 0xffc2a0}, {0x451612, 0x963528, 0xf18a5a},
        {0x261819, 0x652f2b, 0xaf5443}, {0x22212a, 0x517786, 0xa6c1be}, {0x593221, 0xcb7755, 0xffdda9},
        {0x744930, 0xffe6b7, 0xfffbea}, {0x276270, 0x89cecf, 0xfaffec}, {0x2f341d, 0x829050, 0xe3dc85},
        {0x1a2a20, 0x395a43, 0xa8bf78}, {0x784f26, 0xe3b35e, 0xffefb2}};
    struct Vertex
    {
        V pos;
        float light, thread;
    };
    struct Surface
    {
        int offset, rows, columns;
        Ink pigment;
        bool cull;
    };
    struct Section
    {
        float x, y, z, height, halfWidth;
    };
    struct Sample
    {
        float depth;
        int value;
    };
    std::array<std::array<PixelARGB, 256>, count> palette{};
    std::vector<Sample> buffer;
    std::vector<Vertex> mesh;
    std::vector<Surface> parts;
    V points[N]{};
    Image print;
    R lastBounds{};
    int w = 0, h = 0, scene = -1;
    float yaw = 0, tilt = 0, scale = 1;
    float cx = 1, sx = 0, cy = 1, sy = 0;
    float centre = 420;
    float travel = 0;
    Display view;
    Patch patch{};
    static constexpr float tau = 6.28318530718f;
    static float unit(float x) { return std::clamp(x, 0.f, 1.f); }
    static float arch(float x) { return std::sin(pi * unit(x)); }
    static float cap(float x) { return std::sqrt(std::max(0.f, 4 * x * (1 - x))); }
    static float hill(float x, float location, float width)
    {
        x = (x - location) / width;
        float t = unit(1 - x * x);
        return t * t;
    }
    V rotate(V p) const
    {
        p.x -= centre;
        float z = p.z * cy - p.x * sy;
        return {p.x * cy + p.z * sy, p.y * cx - z * sx, z * cx + p.y * sx};
    }
    static V perspective(V v)
    {
        float s = 1920.f / (1920.f - v.z);
        return {v.x * s, v.y * s, v.z};
    }
    // Each swept section has its own unwrapped fibre coordinate. The tiny
    // engraving strokes follow the tissue around bends and stay on it in 3D.
    template <typename Function>
    void surface(Ink colour, int rows, int columns, float threads, Function f, float begin = 0,
                 float end = tau, bool cull = false)
    {
        int start = int(mesh.size());
        bool closed = end - begin >= tau - .001f;
        int stride = columns + 1;
        parts.push_back({start, rows, columns, colour, cull && closed});
        for (int row = 0; row <= rows; ++row)
        {
            float t = float(row) / rows;
            for (int column = 0; column <= columns; ++column)
            {
                float s = float(column) / columns;
                float a = std::lerp(begin, end, s);
                auto v = f(t, std::cos(a), std::sin(a));
                float fibre = threads > 0 ? s * threads + .11f * std::sin(a * 5 + 14 * t)
                                          : -threads * t + .16f * std::sin(9 * a + 5 * t);
                mesh.push_back({rotate(v), 0, fibre});
            }
        }
        for (int row = 0; row <= rows; ++row)
            for (int column = 0; column <= columns; ++column)
            {
                int i = start + row * stride + column;
                auto along = mesh[row == rows ? i : i + stride].pos - mesh[row ? i - stride : i].pos;
                auto around = mesh[column == columns ? (closed ? i - columns + 1 : i) : i + 1].pos -
                              mesh[column ? i - 1 : (closed ? i + columns - 1 : i)].pos;
                auto normal = along.cross(around);
                float sign = normal.z < 0 ? -1.f : 1.f;
                float inv = sign / std::sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z +
                                             .00001f);
                // Warm diffuse light from above the plate with a reflected rim.
                float sun = (-.28f * normal.x - .75f * normal.y + .59f * normal.z) * inv;
                float viewer = normal.z * inv;
                mesh[i].light = 50 + 131 * std::max(0.f, sun) + 55 * viewer - std::max(0.f, -sun) * 41;
            }
    }
    template <typename Function>
    void tube(Ink colour, int rows, int sides, float threads, Function f, float begin = 0, float end = tau)
    {
        Section ring{};
        float previous = -1;
        surface(
            colour, rows, sides, threads,
            [&](float t, float co, float si) -> V
            {
                if (t != previous)
                {
                    ring = f(t);
                    previous = t;
                }
                return {ring.x, ring.y + co * ring.height, ring.z + si * ring.halfWidth};
            },
            begin, end, true);
    }
    void oval(Ink colour, float x, float y, float z, float a, float b, float c)
    {
        tube(colour, a > 11 ? 18 : 9, b > 12 ? 20 : 10, std::floor(b * 1.4f),
             [=](float t) -> Section
             {
                 float r = .01f + arch(t);
                 return {x - a * std::cos(t * pi), y, z, b * r, c * r};
             });
    }

    // Depth test against every surface, including the backs of the cut walls.
    // Rasterising to one reusable transparent image avoids a graphics call
    // per facet and preserves identical occlusion in both JUCE renderers.
    void triangle(const Vertex& p, const Vertex& q, const Vertex& r, int colour, bool cull)
    {
        V a = p.pos, b = q.pos, c = r.pos;
        V u = b - a, v = c - a;
        float det = u.x * v.y - v.x * u.y;
        if ((cull && det > 0) || std::abs(det) < .00001f)
            return;
        int x1 = std::max(1, int(std::min({a.x, b.x, c.x})));
        int x2 = std::min(w - 2, int(std::max({a.x, b.x, c.x})));
        int y1 = std::max(1, int(std::min({a.y, b.y, c.y})));
        int y2 = std::min(h - 2, int(std::max({a.y, b.y, c.y})));
        float inv = 1 / det;
        float vu = v.y * inv, uu = -u.y * inv;
        for (int y = y1; y <= y2; ++y)
        {
            float j = ((x1 - a.x) * v.y - (y - a.y) * v.x) * inv;
            float k = ((y - a.y) * u.x - (x1 - a.x) * u.y) * inv;
            for (int x = x1; x <= x2; ++x, j += vu, k += uu)
            {
                if (j < -.00002f || k < -.00002f || j + k > 1.00002f)
                    continue;
                auto& pixel = buffer[y * w + x];
                float z = a.z + u.z * j + v.z * k;
                if (z <= pixel.depth)
                    continue;
                float l = p.light + (q.light - p.light) * j + (r.light - p.light) * k;
                float thread = p.thread + (q.thread - p.thread) * j + (r.thread - p.thread) * k;
                float etch = std::abs(thread - std::floor(thread) - .5f);
                l -= std::max(0.f, 1 - etch * 5.7f) * (94 - .16f * l);
                pixel = {z, colour * 256 + std::clamp(int(l), 0, 255)};
            }
        }
    }
    void engrave()
    {
        if (w != print.getWidth() || h != print.getHeight())
            print = Image(Image::ARGB, w, h, true, SoftwareImageType());
        Image::BitmapData image(print, Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
        {
            auto* dest = reinterpret_cast<PixelARGB*>(image.getLinePointer(y));
            for (int x = 0; x < w; ++x)
            {
                auto* px = &buffer[y * w + x];
                if (px->value < 0)
                {
                    dest[x].setARGB(0, 0, 0, 0);
                    continue;
                }
                auto id = px->value >> 8;
                float drop = px->depth - std::min({px[-w].depth, px[w].depth, px[-1].depth, px[1].depth});
                float rise = std::max({px[-w].depth, px[w].depth, px[-1].depth, px[1].depth}) - px->depth;
                int v = px->value & 255;
                if (id != Sky)
                {
                    // Pen outlines at occlusions, a dry brush in the grooves.
                    unsigned grain = (unsigned(x) * 83147u + unsigned(y) * 716909u) * 2654435761u;
                    v += int((grain ^ (grain >> 13)) & 31) - 15;
                    if (drop > 4.f || rise > 6.f)
                        v = std::min(v, 15);
                    else if ((px[1].value >> 8) != id || (px[w].value >> 8) != id)
                        v = std::min(v, 48);
                }
                dest[x] = palette[id][std::clamp(v, 0, 255)];
            }
        }
    }
    void render(R bounds)
    {
        // Keep a fixed registration through changes of pressure or mouth
        // opening. Reframe only for camera rotation and extreme morphologies.
        float halfX = 0, halfY = 0;
        auto fit = [&](V p)
        {
            halfX = std::max(halfX, std::abs(p.x));
            halfY = std::max(halfY, std::abs(p.y));
        };
        for (int section = -5; section <= 5; ++section)
            for (auto y : {-1.f, 1.f})
                for (auto z : {-1.f, 1.f})
                {
                    float t = section * .2f;
                    float reach = 119 - 49 * t * t * t * t;
                    fit(perspective(rotate({centre + centre * t, y * reach, z * 42})));
                }
        for (auto& vertex : mesh)
        {
            vertex.pos = perspective(vertex.pos);
            fit(vertex.pos);
        }
        scale = .492f * std::min(w / halfX, h / halfY);
        for (int i = 0; i < N; ++i)
        {
            auto v = perspective(rotate(points[i]));
            anchors[i] = bounds.getCentre() +
                         PointF{v.x * scale * bounds.getWidth() / w, v.y * scale * bounds.getHeight() / h};
        }
        for (auto& vertex : mesh)
        {
            auto& pos = vertex.pos;
            pos.x = pos.x * scale + w * .5f;
            pos.y = pos.y * scale + h * .5f;
        }
        buffer.assign(size_t(w) * h, {-10000, -1});
        for (auto part : parts)
            for (int i = 0; i < part.rows; ++i)
                for (int j = 0; j < part.columns; ++j)
                {
                    auto k = part.offset + i * (part.columns + 1) + j;
                    auto m = k + part.columns + 1;
                    triangle(mesh[k], mesh[m], mesh[k + 1], part.pigment, part.cull);
                    triangle(mesh[k + 1], mesh[m], mesh[m + 1], part.pigment, part.cull);
                }
        engrave();
    }
    float opening(float distance) const
    {
        float index = unit(distance) * (tract::cells - 1);
        int i = std::min(int(index), tract::cells - 2);
        return std::sqrt(std::clamp(std::lerp(view.area[i], view.area[i + 1], index - i), 0.f, 7.f));
    }
    // A few pale strokes in the open section follow the measured airflow.
    // Keep them in the same depth buffer as the moving tract so that teeth
    // and soft tissues can occlude them from any viewing angle.
    template <typename Curve> void breath(float from, float to, Curve path)
    {
        if (!view.active || view.flow < .001f ||
            (scene >= 12 && scene <= 15 && view.vibration[scene - 12] < .0001f) ||
            (scene >= 10 && scene <= 11 && view.movement[scene - 10] < .0001f))
            return;
        float flow = unit(view.flow * 3.8f);
        for (int j = 0; j < 24; ++j)
        {
            float x = std::fmod(1000 + j * 41.667f - travel, 1000.f);
            if (x < from || x >= to)
                continue;
            float offset = std::sin(j * 3.9f);
            tube(Sky, 7, 4, 0,
                 [&](float t) -> Section
                 {
                     float u = unit((x - from + t * (11 + 18 * flow)) / (to - from));
                     auto a = path(u);
                     float r = (.7f + .84f * flow) * cap(t) * (1.2f - t);
                     return {a.x, a.y + offset * a.height * .38f, a.z, r, r};
                 });
        }
    }
    // The lip end is at the left. The roof is relatively rigid while the
    // tongue and pharynx follow the areas of the solver's oral sections.
    void mouth(float end)
    {
        float bill = patch[Beak], teeth = patch[Teeth];
        float gap = 9 + 44 * view.jaw + 34 * view.lips;
        float start = 8 + 60 * (1 - bill);
        float length = end - start;
        auto xpos = [&](float t) { return start + t * length; };
        auto roof = [](float t) { return -18 - 17 * arch(t) - 17 * hill(t, .24f, .42f); };
        auto floor = [&](float t) { return 25 + (gap - 22) * (1 - t) + 14 * arch(t); };
        auto channel = [&](float t) { return roof(t) + 1 + 29 * opening(1 - .83f * t); };
        auto tongueTop = [&](float t)
        { return std::min(floor(t) - 3, channel(t) + 8 * (view.tongue - .5f) * std::sin(8 * t)); };
        if (*std::min_element(view.area.begin(), view.area.end()) > .015f)
            breath(start, end,
                   [&](float t) -> Section
                   {
                       float r = .5f * (tongueTop(t) - roof(t));
                       return {xpos(t), roof(t) + r, 9, r, r};
                   });
        // The inner wall curves back at the corner of the mouth.
        surface(
            Lumen, 27, 25, 29,
            [&](float t, float co, float si) -> V
            {
                float q = std::lerp(.175f + .34f * (-si), 1.02f, t);
                float radius = .5f * (floor(q) - roof(q));
                return {xpos(q), roof(q) + radius + co * (radius + 4), -9 + 28 * si};
            },
            pi, tau);
        tube(Blood, 28, 12, 23,
             [&](float t) -> Section
             {
                 float q = .18f + .4f * t;
                 float r = 1 + arch(t) * 8;
                 return {xpos(q), roof(q) + 9 + 40 * t * t, -8, r, r};
             });
        // Arched nasal branch, connective tissue and soft palate.
        tube(Flesh, 38, 20, 62,
             [&](float t) -> Section
             {
                 float q = .23f + .8f * t, r = .7f + 23 * cap(t);
                 return {xpos(q), roof(q) - 6 - 16 * arch(t) - 7 * hill(t, .36f, .3f), -4, r, r * 1.7f};
             });
        tube(Bone, 44, 16, 30,
             [&](float t) -> Section
             {
                 float q = .11f + .85f * t, r = .9f + 5 * cap(t);
                 return {xpos(q), roof(q) - 2, 20, r, r * 1.65f};
             });
        tube(Vein, 42, 16, 18,
             [&](float t) -> Section
             {
                 float q = .26f + .59f * t;
                 float r = 2 + 2 * arch(t) + view.nasal * (5 + 8 * t);
                 return {xpos(q), roof(q) - 25 * arch(t) - 9 + 22 * hill(t, 1, .17f), 39, r, r};
             });
        for (int j = 0; j < 3; ++j)
            tube(Bone, 20, 10, 12,
                 [&](float t) -> Section
                 {
                     float q = .3f + .115f * j + .17f * t;
                     return {xpos(q), roof(q) - 24 * arch(q) - 10 + 5 * arch(t), 43, 1 + 3 * cap(t), 3};
                 });
        // Upper and lower cornified plates taper to points in a bird.
        for (int sign : {-1, 1})
        {
            float base = sign == 1 ? .062f : .0f;
            tube(bill > .42f ? Horn : Flesh, 48, 24, 45,
                 [&](float t) -> Section
                 {
                     float q = base + t * (sign > 0 ? .99f : .63f);
                     float edge = sign < 0 ? roof(q) : floor(q);
                     float r = .9f + cap(t) * (15 + 9 * hill(t, .61f, .26f)) * (1 - bill * .29f * (1 - t));
                     float curve = sign < 0 ? 10 * bill * std::exp(-10.f * t) : 11 * bill * (1 - t);
                     return {xpos(q), edge + sign * r + curve, 0, r, r * 1.72f};
                 });
            tube(Bone, 36, 10, 9,
                 [&](float t) -> Section
                 {
                     float q = base + .012f + t * (sign > 0 ? .89f : .58f);
                     float r = .27f + 3.6f * cap(t);
                     return {xpos(q),
                             (sign < 0 ? roof(q) + 13 * bill * std::exp(-10.f * t)
                                       : floor(q) + 11 * bill * (1 - t)) +
                                 sign * r,
                             4 + 20 * cap(t), r, r * .9f};
                 });
            if (teeth > .02f)
            {
                int n = 3 + int(6 * teeth);
                for (int j = 0; j < n; ++j)
                {
                    float q = .085f + j * .039f + (sign > 0 ? .015f : 0);
                    float gum = sign < 0 ? roof(q) - 6 : floor(q) + 5 + 9 * bill;
                    float delta = std::max(0.f, floor(q) - roof(q));
                    float travel = 9 + (.51f - .44f * view.dentalGap) * delta * (1 - .05f * j);
                    // Flat incisors give way to taller pointed teeth at
                    // high projection or when combined with a bill.
                    float sharp = unit((teeth - .56f) * 2.25f + bill * .48f);
                    float tall = std::min(7 + (19 + 16 * sharp) * teeth, travel);
                    surface(Pearl, 10, 10, 9,
                            [&](float t, float co, float si) -> V
                            {
                                float taper =
                                    std::lerp(.16f * t * t + .84f * unit(10 * t - 9), .95f * t * t, sharp);
                                float r = (2 + 3 * teeth) * (1 - taper);
                                return {xpos(q) + co * r - 3 * t, gum - sign * tall * t, 28 + si * r};
                            });
                }
            }
        }
        // The tip, blade and base have separate curvature. The lower muscle
        // bundles terminate behind the jaw hinge.
        float tip = .08f + .14f * (1 - view.tongue) + .018f * bill;
        tube(TongueRed, 60, 28, 48,
             [&](float t) -> Section
             {
                 float q = std::lerp(tip, .98f, t);
                 float top = std::lerp(floor(q) + 2, tongueTop(q), std::sin(pi * .5f * unit(t * 2.3f)));
                 float bottom = std::max(top + 6, floor(q) + 5);
                 float r = .5f * (bottom - top) * (.05f + .95f * std::min(1.26f, cap(t) * 1.35f));
                 return {xpos(q), top + r, 3, r + .2f, .5f + 28 * cap(t)};
             });
        for (int j = 0; j < 8; ++j)
            tube(j == 7 ? Blood : Flesh, 28, 8, 0,
                 [&](float t) -> Section
                 {
                     float q = .38f + .025f * j + (.66f - .024f * j) * t;
                     float y = std::lerp(floor(q) + 7, 21.f, t) + 5 * arch(t) + 2.8f * j;
                     float r = .5f + 2 * cap(t);
                     return {xpos(q), y, 31 + 1.3f * j, r, r};
                 });
        float nostril = xpos(.31f);
        oval(Horn, nostril, roof(.31f) - 16, 41, 19, 9, 8);
        oval(Lumen, nostril - 3, roof(.31f) - 17, 47, 12, 4 + 5 * view.nasal, 4);
        points[Beak] = {xpos(.09f), roof(.09f) - 6, 8};
        points[Teeth] = {xpos(.183f), roof(.183f) + 8 + 7 * teeth, 21};
        points[Gape] = {xpos(.27f), floor(.27f) + 12, 20};
        points[Tongue] = {xpos(.56f), tongueTop(.56f) + 7, 25};
        points[Nose] = {xpos(.52f), roof(.52f) - 42, 33};
        points[Throat] = {xpos(.93f), -12 + 6 * opening(.27f), 15};
    }

    void trachea(float from, float to)
    {
        float flex = patch[Throat] - .5f;
        auto shape = [&](float t)
        {
            float r = 25 + 6 * opening(.26f * (1 - t)) + 9 * flex;
            return Section{std::lerp(from, to, t), 7 * std::sin(t * tau) - 9 * flex, 0, r, r * .89f};
        };
        int ribs = std::max(6, int((to - from) / 14));
        breath(from, to, shape);
        tube(Lumen, 32, 18, 50, shape, pi, tau);
        for (int sign : {-1, 1})
            tube(Flesh, 36, 16, 21,
                 [&](float t) -> Section
                 {
                     auto a = shape(t);
                     return {a.x, a.y + sign * (a.height - 3), 2, 8, 12};
                 });
        // Keep a slit in the rings facing the reader to expose the airway.
        for (int j = 0; j < ribs; ++j)
            tube(
                Ring, 7, 25, -3,
                [&](float t) -> Section
                {
                    auto a = shape((j + t * 1.01f) / ribs);
                    float fillet = 2.6f + 4.8f * cap(t);
                    a.height += fillet;
                    a.halfWidth += fillet;
                    return a;
                },
                2.06f, tau + 1.08f);
        auto a = shape(.52f);
        points[Length] = {a.x, a.y + a.height + 5, 11};
    }
    void pouch(float x, float y, float size)
    {
        float sac = patch[Sac], pulse = view.sacInflation;
        float rx = size * (29 + 41 * sac + 12 * pulse);
        float ry = size * (17 + 20 * sac + 11 * pulse);
        float z = 26;
        float port = 5 + 6 * sac + 8 * view.membraneMotion;
        surface(Vein, 26, 16, 20, [&](float t, float co, float si) -> V
                { return {x - .86f * rx - 17 * arch(t) + co * port, std::lerp(0.f, y, t), z + si * port}; });
        tube(Pouch, 35, 32, 63,
             [&](float t) -> Section
             {
                 float r = (.01f + arch(t)) * (.7f + .53f * t);
                 return {x - rx * std::cos(pi * t), y - 7 * arch(t), z, ry * r, ry * r};
             });
        for (int j = -3; j <= 3; ++j)
            tube(j == 0 ? Blood : Bone, 31, 5, 0,
                 [&](float t) -> Section
                 {
                     float angle = .38f * j + .18f * std::sin(7 * t + .8f * j);
                     float r = ry * (.01f + arch(t)) * (.7f + .53f * t);
                     return {x - rx * std::cos(pi * t), y - 7 * arch(t) + r * std::sin(angle),
                             z + r * std::cos(angle), 1, .87f};
                 });
        float rad = 6 + 10 * patch[Membrane] + 9 * view.membraneMotion;
        oval(TongueRed, x - .86f * rx - 17, y * .51f, z + 10, rad, rad * .65f, rad * .45f);
        points[Sac] = {x + rx * .24f, y - ry * .45f, z + ry};
        points[Membrane] = {x - rx * .86f - 17, y * .51f, z + 12};
    }
    // Twin inflow branches, cut through the medial plane. The lumen narrows
    // between a pair of adducted cushions. Show the solver's mean excursion
    // and contact rather than trying to display audio-rate oscillations.
    void syrinx(float left, float right, float size, float excursion = -1, float contact = -1,
                float tension = -1, float pulse = -1)
    {
        float twin = pulse < 0 ? patch[Twin] : .55f * patch[Twin] + .45f * pulse;
        float press = unit(.48f * patch[Effort] + .3f * view.pressure + .16f * view.envelope);
        float closure = unit(.65f * patch[Closure] + .35f * (contact < 0 ? view.contact : contact));
        float gap = 2 + 10 * (1 - closure) + 29 * (excursion < 0 ? view.valveExcursion : excursion);
        float hinge = .38f + .17f * (tension < 0 ? patch[Stretch] : tension);
        auto x = [&](float t) { return std::lerp(left, right, t); };
        auto span = [&](float t) { return size * (30 + (38 + 18 * press) * hill(t, .51f, .49f)); };
        breath(left, x(.52f),
               [&](float t) -> Section { return {x(.52f * t), 0, 0, std::lerp(21.f, gap, t), 0}; });
        tube(
            Lumen, 44, 24, 58,
            [&](float t) -> Section
            {
                float u = t * .635f;
                float r = span(u) * (1 - .45f * hill(t, 1, .12f));
                return {x(u), 0, -5, r, r * .72f};
            },
            pi, tau);
        for (int sign : {-1, 1})
        {
            // Axially ringed bronchi turn out of the section plane.
            auto branch = [&](float t) -> Section
            {
                float radius = size * (22 + 7 * press - 4 * t + 2 * std::cos(4 * t));
                float d = size * (33 + (35 + twin * 20) * std::sin(2.1f * t));
                return {x(.55f + .45f * t), sign * d, size * (-6 + 24 * sign * t), radius, radius};
            };
            tube(Lumen, 23, 18, 31, branch, pi, tau);
            for (int j = 0; j < 12; ++j)
                tube(
                    Ring, 6, 21, -3,
                    [&](float t) -> Section
                    {
                        auto a = branch((j + t * .98f) / 12);
                        float bulge = size * (1 + 3.7f * cap(t));
                        a.halfWidth += bulge;
                        a.height += bulge;
                        return a;
                    },
                    j < 5 ? 2.1f : 0.f, j < 5 ? tau + 1.0f : tau);
            // The muscles run along the cut, wrapping the bifurcation.
            for (int strip = 0; strip < 5; ++strip)
                tube(strip == 0  ? Bone
                     : strip < 3 ? Flesh
                                 : Blood,
                     42, 15, 22,
                     [&](float t) -> Section
                     {
                         float u = t * (.82f - strip * .013f);
                         float lift = (2 - strip) * 8.f * arch(t);
                         float mid = span(u) + size * (lift + 41 * hill(t, 1, .21f));
                         float r = .2f + size * (strip == 0 ? 4.7f : 10.f) * cap(t);
                         return {x(u), sign * mid, 1 + size * strip * 2, r, r * 1.5f};
                     });
            float level = size * (gap + 3 * sign * twin);
            // Show the interval as a change of stretch on the second margin.
            const float reach = sign < 0 ? .685f + .055f * patch[Interval] / 24 : .685f;
            auto cushion = [&](float t) -> Section
            {
                float u = std::lerp(.15f, reach, t);
                float curl = 3 * patch[Roughness] * std::sin(31 * t) * std::cos(18 * t);
                float radius = size * arch(t) * (15 + 9 * patch[Material]) + .2f;
                float margin = level + size * ((23 + 12 * patch[Body]) * (1 - hill(u, hinge, .3f)) + curl);
                float centreLine = std::lerp(span(u) * .92f, margin + radius, unit(arch(t) * 1.4f));
                return {x(u), sign * centreLine, 13 * size, radius, size * (.2f + 17 * cap(t))};
            };
            tube(TongueRed, 60, 24, 40, cushion);
            tube(Pearl, 55, 12, 16,
                 [&](float t) -> Section
                 {
                     auto a = cushion(t);
                     float b = .2f + (2 + 3 * patch[Colour]) * size * cap(t);
                     return {a.x, a.y - sign * (a.height - 1), a.z + 1, b, b * 1.5f};
                 });
            tube(Bone, 27, 12, 14,
                 [&](float t) -> Section
                 {
                     float u = .52f + .29f * t;
                     float r = 1.f + size * (5 + 10 * t) * cap(t);
                     return {x(u), sign * size * (1 + 42 * t * t), 12 * size, r, r};
                 });
            // Fine tendons over the muscle. One end is pinned at the joint.
            for (int j = 0; j < 6; ++j)
                tube(j == 0 ? Bone : Flesh, 27, 6, 0,
                     [&](float t) -> Section
                     {
                         float u = .06f + (.47f + .015f * j) * t;
                         float distance = span(u) + size * ((10 - 4.f * j) * arch(t) - 7 * hill(t, 1, .28f));
                         float r = .36f + .63f * size * cap(t);
                         return {x(u), sign * distance, size * 19, r, r};
                     });
            if (sign < 0)
            {
                auto a = cushion(.53f);
                points[Material] = {x(.26f), -span(.26f), 13};
                points[Roughness] = {a.x, a.y + a.height, 17};
                auto end = cushion(.89f);
                points[Interval] = {end.x, end.y, 17};
                points[Stretch] = {x(hinge), -span(hinge) - 3, 19};
                auto b = branch(.5f);
                points[Air] = {b.x, b.y, b.z + b.height};
            }
            else
            {
                auto a = cushion(.31f);
                points[Closure] = {a.x, a.y - a.height, 14};
                points[Colour] = {x(.22f), span(.22f) - 7, 14};
                points[Body] = {x(.43f), span(.43f), 14};
                auto b = branch(.58f);
                points[Effort] = {b.x, b.y, b.z + b.height};
                points[Grit] = {x(.92f), b.y + 16, b.z + 13};
            }
        }
        points[Twin] = {x(.7f), 17, 14};
        points[Resonance] = {x(.77f), -53, 16};
    }
#include "Organs.inc"
    void build()
    {
        mesh.clear();
        parts.clear();
        if (scene == 10 || scene == 11)
            sourcePlate(scene - 10);
        else if (scene >= 12 && scene <= 15)
            chamberPlate(scene - 12);
        else if (scene == TissueView)
        {
            centre = 355;
            trachea(5, 153);
            syrinx(139, 700, 1.16f);
        }
        else
        {
            centre = 414;
            float rear = 313 + 55 * (patch[Length] - 1);
            float valve = 513 + 50 * (patch[Length] - 1);
            if (scene == MouthView)
            {
                rear = 429;
                valve = 620;
            }
            mouth(rear);
            trachea(rear - 16, valve + 12);
            syrinx(valve, 820, scene == MouthView ? .84f : 1.f);
            if (scene == MouthView || patch[Sac] > .005f || patch[Membrane] > .005f)
                pouch(std::lerp(rear, valve, .54f), -73, scene == MouthView ? 1.36f : 1.f);
        }
    }

  public:
    Plate()
    {
        for (int i = 0; i < count; ++i)
            for (int j = 0; j < 256; ++j)
            {
                auto pigment = colours[i];
                auto shadow = C(0xff000000 | pigment.shade);
                auto base = C(0xff000000 | pigment.base);
                auto sun = C(0xff000000 | pigment.sun);
                auto shade = j < 128 ? shadow.interpolatedWith(base, j / 128.f)
                                     : base.interpolatedWith(sun, (j - 128) / 127.f);
                palette[i][j].setARGB(255, shade.getRed(), shade.getGreen(), shade.getBlue());
            }
    }
    void draw(G& g, R bounds, const Patch& p, const Display& d, float y, float t, int which)
    {
        if (bounds.isEmpty())
            return;
        float resolution = std::min(d.active ? 1.24f : 1.55f, 1500.f / bounds.getWidth());
        int width = std::max(4, roundToInt(bounds.getWidth() * resolution));
        int height = std::max(4, roundToInt(bounds.getHeight() * resolution));
        if (scene != which || lastBounds != bounds || patch != p || yaw != y || tilt != t || d.active ||
            view.active || view.area != d.area || view.nasal != d.nasal ||
            view.membraneMotion != d.membraneMotion || view.sacInflation != d.sacInflation ||
            view.dentalGap != d.dentalGap || view.jaw != d.jaw || view.tongue != d.tongue ||
            view.lips != d.lips || view.pressure != d.pressure || view.valveExcursion != d.valveExcursion ||
            view.contact != d.contact || view.envelope != d.envelope || view.movement != d.movement ||
            view.impact != d.impact || view.vibration != d.vibration)
        {
            // Integrate on the foreground note's audio clock. A repaint
            // while the host is paused must not advance the air column.
            if (d.active)
            {
                float dt = d.note == view.note ? d.elapsed - view.elapsed : d.elapsed;
                travel = std::fmod(travel + std::clamp(dt, 0.f, .1f) * 1000 * unit(d.flow * 3.1f), 1000.f);
            }
            lastBounds = bounds;
            scene = which;
            w = width;
            h = height;
            patch = p;
            view = d;
            yaw = y;
            tilt = t;
            cy = std::cos(yaw);
            sy = std::sin(yaw);
            cx = std::cos(tilt);
            sx = std::sin(tilt);
            build();
            render(bounds);
        }
        g.drawImage(print, bounds);
    }
};
