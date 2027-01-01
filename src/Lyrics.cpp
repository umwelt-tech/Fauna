#include "Lyrics.h"
#include "AnatomyData.h"
#include <cctype>
#include <numbers>

namespace helio::tract
{
int find(std::string_view code)
{
    for (int j = 0; j < sounds; ++j)
        if (code == phones[j].code)
            return j;
    return -1;
}
namespace
{
using Text = std::string_view;
struct Entry
{
    Text word, pronunciation;
    bool operator<(const Entry& e) const { return word < e.word; }
};
Text lookup(Text word)
{
    // Text points into the plug-in's read-only data. The small index is
    // built once, only on the first English pronunciation request.
    static const auto dictionary = []()
    {
        std::vector<Entry> index;
        index.reserve(136000);
        Text data(AnatomyData::cmudict_dict, AnatomyData::cmudict_dictSize);
        while (!data.empty())
        {
            auto end = data.find('\n');
            Text row = data.substr(0, end);
            auto s = row.find(' ');
            if (s != row.npos)
            {
                auto pronunciation = row.substr(s + 1);
                index.push_back({row.substr(0, s), pronunciation.substr(0, pronunciation.find(" #"))});
            }
            if (end == data.npos)
                break;
            data.remove_prefix(end + 1);
        }
        index.push_back({"synth", "S IH1 N TH"});
        std::sort(index.begin(), index.end());
        return index;
    }();
    auto it = std::lower_bound(dictionary.begin(), dictionary.end(), Entry{word, {}});
    return it != dictionary.end() && it->word == word ? it->pronunciation : Text();
}

// These are default readings for quick lyric entry. An explicit CMU variant
// such as read(1) or read(2) always wins. A slash-prefixed pronunciation is explicit.
struct Word
{
    std::string text;
    char stop;
    bool focus;
};
Text pronunciation(Text word, Text prior, Text next)
{
    if (word.ends_with("(1)"))
        return lookup(word.substr(0, word.size() - 3));
    if (word == "wind" && prior != "to" && next != "up" && next != "down" && next != "the" && next != "it")
        return lookup("wind(2)");
    if (word == "read" && prior != "have" && prior != "had" && prior != "has" && prior != "already")
        return lookup("read(2)");
    if (!next.empty())
    {
        if (word == "the" || word == "to")
        {
            auto after = lookup(next);
            bool vowel = !after.empty() && Text("AEIOU").find(after.front()) != Text::npos;
            if (word == "the" && vowel)
                return lookup("the(3)");
            if (word == "to" && !vowel)
                return lookup("to(3)");
        }
        if (word == "for")
            return lookup("for(2)");
        if (word == "are" && !prior.empty())
            return lookup("are(2)");
        if (word == "is" && !prior.empty())
            return lookup("is(2)");
        if (word == "your")
            return "Y ER0";
        if (word == "of")
            return "AH0 V";
        if (word == "was")
            return lookup("was(2)");
    }
    return lookup(word);
}
using speech::Segment;
bool unstressed(Text word)
{
    static constexpr Text light[] = {
        "a",     "an",  "and", "are",    "as",   "at",   "be",   "been",  "but",   "by",   "can",
        "could", "did", "do",  "for",    "from", "had",  "has",  "have",  "he",    "her",  "him",
        "his",   "i",   "if",  "in",     "is",   "it",   "its",  "me",    "my",    "of",   "on",
        "or",    "our", "she", "should", "than", "that", "the",  "them",  "there", "they", "this",
        "to",    "us",  "was", "we",     "were", "will", "with", "would", "you",   "your"};
    return std::binary_search(std::begin(light), std::end(light), word);
}
bool append(Text pron, std::vector<Segment>& score, bool end, bool weak)
{
    if (pron.empty())
        return false;
    while (!pron.empty())
    {
        auto gap = pron.find(' ');
        auto token = pron.substr(0, gap);
        if (gap == pron.npos)
            pron = {};
        else
            pron.remove_prefix(gap + 1);
        if (token.empty())
            continue;
        int tone = -1;
        if (token.back() >= '0' && token.back() <= '2')
        {
            tone = token.back() - '0';
            token.remove_suffix(1);
        }
        std::string name(token);
        for (auto& c : name)
            c = char(std::tolower(static_cast<unsigned char>(c)));
        if (name == "hh")
            name = "h";
        if (name == "ah" && tone == 0)
            name = "ax";
        int id = name == "ey" ? EI : name == "ow" ? OU : find(name);
        if (id < 0)
            return false;
        float energy = tone < 0 ? .76f : tone == 0 ? .60f : tone == 1 ? .91f : .78f;
        float ms = phones[id].ms * .84f;
        if (vocalic(id))
        {
            if (id >= AY)
                ms = tone == 0 ? 90 : tone == 1 ? 160 : 124;
            else
            {
                bool shortVowel = id == IH || id == AH || id == UH || id == EH;
                ms = tone == 0 ? 63 : tone == 1 ? (shortVowel ? 101 : 123) : 95;
            }
            if (pron.empty())
                ms += end ? 42 : 12;
        }
        float pitch = tone == 1 ? 1.4f : tone == 0 ? -.5f : .08f;
        score.push_back({id, int(std::round(ms)), energy, pitch, tone, pron.empty(), weak});
    }
    return true;
}
} // namespace

bool speech::parse(Text words, std::vector<Segment>& items, bool& question, std::string& why, bool continues)
{
    items.clear();
    why.clear();
    question = false;
    if (words.size() > 240)
    {
        why = "Use up to 240 UTF-8 bytes.";
        return false;
    }
    std::vector<Word> tokens;
    std::string current;
    int capitals = 0, lower = 0;
    for (size_t i = 0; i <= words.size(); ++i)
    {
        unsigned char c = i == words.size() ? ' ' : static_cast<unsigned char>(words[i]);
        if (c == 0xe2 && words.substr(i, 3) == "\xe2\x80\x99")
        {
            current.push_back('\'');
            i += 2;
            continue;
        }
        if (!std::isspace(c) && Text(".,?!:;-").find(char(c)) == Text::npos)
        {
            capitals += c >= 'A' && c <= 'Z';
            lower += c >= 'a' && c <= 'z';
            current += char(std::tolower(c));
            continue;
        }
        if (!current.empty())
            tokens.push_back({current, 0, capitals >= 2 && !lower});
        capitals = lower = 0;
        current.clear();
        if (c == '?')
            question = true;
        if (!tokens.empty() && Text(".,?!:;").find(char(c)) != Text::npos)
            tokens.back().stop = char(c);
    }
    for (size_t i = 0; i < tokens.size(); ++i)
    {
        auto& word = tokens[i];
        Text prior = i && !tokens[i - 1].stop ? Text(tokens[i - 1].text) : Text();
        Text next = i + 1 < tokens.size() && !word.stop ? Text(tokens[i + 1].text) : Text();
        const auto start = items.size();
        const bool final = next.empty() && !(continues && !word.stop && i + 1 == tokens.size());
        if (!append(pronunciation(word.text, prior, next), items, final, !final && unstressed(word.text)))
        {
            why = "No English pronunciation for '" + word.text + "'. Try / followed by phonemes.";
            return false;
        }
        for (size_t j = start; j < items.size(); ++j)
            items[j].focus = word.focus;
        if (items.size() > start)
            items.back().punctuation = word.stop;
        if (word.stop && i + 1 < tokens.size())
            items.push_back({REST, word.stop == ',' ? 115 : 205, 0, 0, -1, true});
    }
    return true;
}
speech::Segment speech::timing(std::span<const Segment> items, int j, bool question)
{
    int n = int(items.size());
    auto item = items[j];
    int prev = j > 0 ? items[j - 1].phone : REST;
    int next = j + 1 < n ? items[j + 1].phone : REST;
    bool ending = next == REST;
    if (vocalic(item.phone))
    {
        // Pre-fortis clipping, open syllables and phrase-final lengthening.
        if ((next == T || next == K || next == P || next == F || next == SH || next == S) && !item.edge)
            item.ms = int(std::round(.78f * item.ms));
        else if (j + 2 == n && !vocalic(next) && !item.edge)
            item.ms += 26;
    }
    else if (item.phone != REST)
    {
        if (!vocalic(prev) && prev != REST)
            item.ms = int(std::round(item.ms * .87f));
        if (!vocalic(next) && next != REST)
            item.ms = int(std::round(item.ms * .82f));
        if (ending)
            item.ms += 21;
        if (item.phone == L || item.phone == Rr || item.phone == W || item.phone == Yy)
            item.stress *= .94f;
    }
    float f = float(j) / std::max(n - 1, 1);
    float pitch = item.pitch + .47f - f * 1.27f;
    if (j >= n - 2)
        pitch += (question ? 2.95f : -.88f) * (1 - .3f * (n - j - 1));
    item.pitch = std::round(pitch * 10) / 10;
    return item;
}
namespace
{
float unit(float x)
{
    return std::clamp(x, 0.f, 1.f);
}
float mound(float x, float centre, float radius)
{
    const float u = (x - centre) / radius;
    return std::max(0.f, 1 - u * u);
}

// Muscle recruitment, 80 units per nominal contraction. The same
// motor commands act on every animal's moving tissue.
using Force = Motor::Force;
constexpr Force vowelsAtRest[] = {
    // digastric, genioglossus, styloglossus, superior longitudinal,
    // tip protrusion, lip rounding, lip adduction
    {0, 0, 0, 0, 0, 0, 0},         // ax
    {62, -76, -21, -6, 0, 0, 4},   // aa
    {50, 4, 23, -4, 0, -38, -12},  // ae
    {29, 34, 40, 0, 0, -32, -14},  // eh
    {-8, 84, 46, 9, 0, -48, -8},   // iy
    {4, 54, 52, 9, 0, -30, -2},    // ih
    {44, -72, -23, -9, 0, 56, 30}, // ao
    {25, -58, 12, -8, 0, 67, 30},  // ow
    {18, -18, 29, 0, 0, 48, 27},   // uh
    {9, -5, 58, 1, 0, 76, 16},     // uw
    {31, -44, -6, -6, 0, 4, 2},    // ah
    {8, -24, 30, 48, -46, 15, 0},  // er
    {19, 53, 55, 2, 0, -30, -10},  // ey
    {7, 41, 49, 4, 0, 55, 12},     // oe
    {3, 81, 53, 8, 0, 63, 7}       // yy
};
static_assert(std::size(vowelsAtRest) == vowels);

Force vowelForce(int id, bool end)
{
    constexpr int from[] = {AA, AA, AO, EH, AO}, to[] = {IH, UH, IH, IY, UW};
    if (id >= AY)
        id = end ? to[id - AY] : from[id - AY];
    Force f = vowelsAtRest[id];
    // Tension at the margins prevents a cramped jaw from stopping a vowel.
    f[Lateral] = 34;
    return f;
}

// Compile motor commands off the render thread. Consonants anticipate the
// surrounding vowel where it leaves the consonant's articulators free.
Motor instruction(std::span<const Segment> notes, int index)
{
    const auto& n = notes[index];
    const int id = n.phone;
    auto adjacent = [&](int direction)
    {
        for (int i = index + direction; i >= 0 && i < int(notes.size()); i += direction)
        {
            if (notes[i].phone == REST)
                break;
            if (vocalic(notes[i].phone))
                return vowelForce(notes[i].phone, direction < 0);
        }
        return Force{};
    };
    Motor m{};
    auto& f = m.from;
    auto& g = m.to;
    if (vocalic(id))
    {
        f = vowelForce(id, false);
        g = vowelForce(id, true);
        m.start = 16;
        m.finish = 86;
    }
    else
    {
        auto preceding = adjacent(-1), following = adjacent(1);
        Force context{};
        for (int k = 0; k < muscles; ++k)
            context[k] = std::int8_t(.16f * preceding[k] + .28f * following[k]);
        context[Lateral] = 0;
        f = context;
        // Contact commands act on mandible and the relevant muscle group.
        // Tongue grooving or opening the lateral margins leaves an air passage
        // even while the rest of the tongue is in contact with the palate.
        auto contact = [&](Muscle muscle)
        {
            f[Jaw] = -6;
            f[muscle] = 102;
            if (muscle == Tip)
                f[Protrude] = 32;
        };
        auto blade = [&](int projection)
        {
            contact(Tip);
            f[Protrude] = std::int8_t(projection);
            f[Groove] = 48;
        };
        switch (id)
        {
        case M:
        case N:
        case NG:
            contact(id == M ? Lips : id == N ? Tip : Dorsum);
            f[Velum] = 88;
            break;
        case L:
            contact(Tip);
            f[Lateral] = 68;
            break;
        case Rr:
            f = vowelForce(ER, false);
            break;
        case W:
            f = vowelForce(UW, false);
            f[Lips] += 4;
            break;
        case Yy:
            f = vowelForce(IY, false);
            f[Dorsum] += 4;
            break;
        case H:
        case INHALE:
            f = id == H ? following : Force{};
            f[Glottis] = 87;
            break;
        case F:
        case V:
            contact(Teeth);
            f[Groove] = 74;
            break;
        case TH:
        case DH:
            blade(88);
            f[Groove] = 75;
            break;
        case S:
        case Z:
            blade(39);
            f[Round] = -15;
            break;
        case SH:
        case ZH:
            blade(-20);
            f[Round] = 42;
            break;
        case KH:
            contact(Dorsum);
            f[Groove] = 72;
            break;
        case P:
        case B:
            contact(Lips);
            break;
        case T:
        case D:
            contact(Tip);
            break;
        case K:
        case G:
            contact(Dorsum);
            break;
        case CH:
        case JH:
            blade(-20);
            f[Round] = 42;
            f[Groove] = 0;
            break;
        case FLAP:
            contact(Tip);
            break;
        case TRILL:
            f[Jaw] = -6;
            f[Tip] = 76;
            f[Protrude] = 12;
            f[Laxity] = 80;
            break;
        case GLOTTAL:
            f[Glottis] = -96;
            break;
        case REST:
            f = {};
            f[Glottis] = 80;
            break;
        default:
            break;
        }
        if (id >= F && id <= JH)
        {
            const bool voiceless = id <= ZH ? (id - F) % 2 == 0 : id == KH || (id - P) % 2 == 0;
            f[Glottis] = voiceless ? 80 : 18;
        }
        g = f;
        if ((id >= P && id <= JH) || id == FLAP)
        {
            // Only the *force* lets go. The passage opens when the compressed
            // tissue recoils, with timing and flow set by the mechanical state.
            bool affricate = id == CH || id == JH;
            m.start = affricate ? 30 : id == FLAP ? 42 : 55;
            m.finish = m.start + 9;
            if (affricate)
                g[Groove] = 48;
            else
            {
                g = following;
                g[Glottis] = f[Glottis];
            }
        }
    }
    f[Breath] = g[Breath] = id == REST ? 0 : std::int8_t(std::lround(80 * (.45f + .59f * n.stress)));
    return m;
}
} // namespace

float Motor::drive(Muscle muscle, float progress) const noexcept
{
    const float t = unit((100 * progress - start) / std::max(1, finish - start));
    return (from[muscle] + t * (to[muscle] - from[muscle])) * (1.f / 80);
}

// Build the score off the audio thread. A leading slash accepts phonetic
// overrides, for imaginary words and names outside the dictionary.
bool compile(std::string_view text, Line& result, std::string& why)
{
    std::vector<speech::Segment> notes;
    bool question = false;
    why.clear();
    if (text.size() > 240)
    {
        why = "Use up to 240 UTF-8 bytes.";
        return false;
    }
    if (text.starts_with('/'))
    {
        text.remove_prefix(1);
        while (!text.empty())
        {
            auto token = text.substr(0, text.find_first_of(" \t\r\n"));
            text.remove_prefix(std::min(text.size(), token.size() + 1));
            if (token.empty())
                continue;
            std::string code(token);
            for (char& c : code)
                c = char(std::tolower(static_cast<unsigned char>(c)));
            int id = find(code);
            if (id < 0)
            {
                why = "Unknown phone '" + std::string(token) + "'";
                return false;
            }
            notes.push_back({id, phones[id].ms, .91f, 0, 1, id == REST});
        }
    }
    else if (!speech::parse(text, notes, question, why, false))
        return false;
    if (notes.empty() || notes.size() > Line::max)
    {
        why = "Enter 1 to 128 sounds.";
        return false;
    }
    Line line;
    bool seen = false;
    for (int i = 0; i < int(notes.size()); ++i)
    {
        auto n = speech::timing(notes, i, question);
        if (n.phone != REST)
            seen = true;
        if (n.focus)
            n.stress *= 1.1f;
        if (n.weak)
            n.stress *= .93f;
        if (vocalic(n.phone))
            ++line.syllables;
        line.event[line.size++] = n;
    }
    if (!seen)
    {
        why = "Add a voiced sound or consonant.";
        return false;
    }
    line.syllables = std::max(1, line.syllables);
    auto events = std::span(line.event).first(line.size);
    for (int i = 0; i < line.size; ++i)
        line.motor[i] = instruction(events, i);
    result = line;
    return true;
}

void Mouth::Fibre::move(float signal, float force, float omega, float damping, float dt) noexcept
{
    // A reduced mass-spring coordinate. Force falls off with shortening, passive
    // tissue stiffens with strain. Use implicit drag for contact stability.
    const float recruitment = dt * omega * 1.8f;
    recruited += recruitment / (1 + recruitment) * (signal - recruited);
    const float strain = x * x;
    const float acceleration = recruited * (1 - .07f * strain) - x * (1 + .07f * strain) + force;
    const float step = dt * omega;
    v = (v + step * acceleration) / (1 + step * damping);
    x = std::clamp(x + step * v, -1.6f, 1.6f);
}

void Mouth::Branch::tune(float leftArea, float rightArea, float step, float hz, float aperture,
                         float drag) noexcept
{
    const float area = leftArea + rightArea;
    if (aperture <= 0 || area < .0001f)
    {
        *this = {};
        return;
    }
    q = std::tan(std::numbers::pi_v<float> * hz * step);
    coupling = std::min(2.f, 2 * aperture / area);
    l = std::sqrt(coupling * leftArea / area);
    r = std::sqrt(coupling * rightArea / area);
    loss = drag + coupling;
}

float Mouth::Branch::scatter(float& upstream, float& downstream, float contact) noexcept
{
    // Implicit midpoint step for a spring and mass in resonant time.
    // The same area weights drive the mass and return its volume velocity
    // to both waves. The coupling term in loss is l²+r², so the work done
    // on this load comes out of the travelling waves even as the port moves.
    const float pressure = 2 * (l * upstream + r * downstream);
    const float mid = (v + q * (pressure - x)) / (1 + q * (q + loss + contact));
    x += 2 * q * mid;
    v = 2 * mid - v;
    upstream -= l * mid;
    downstream -= r * mid;
    return mid;
}

void Mouth::deform(const Anatomy& a) noexcept
{
    auto q = [&](Muscle i) { return fibre[i].x; };
    const float beak = unit(a.beak);
    const float incisors = unit(a.teeth);
    const float rise = 8.5f + 7.5f * unit(incisors * 1.6f + beak * .84f);
    const float root = q(Root);
    const float blade = .83f + .09f * q(Protrude);
    const float lip = 1 - .02f * beak;
    const float rounding = q(Round) * (1 - .33f * beak);
    const float groove = .104f * unit(q(Groove));
    const float side = .68f * unit(q(Lateral));
    const float velum = unit(q(Velum));
    pose.nasal = velum * velum;
    pose.length = 17.5f * a.length * (1 + .091f * rounding + .089f * beak);
    pose.jaw = unit(.5f + .5f * q(Jaw));
    pose.tongue = unit(.5f + .5f * root);
    pose.dentalGap = 1;
    load.fill(0);
    float smallest = 100;
    for (int i = 0; i < cells; ++i)
    {
        // Sagittal clearance in millimetres, relative to the fixed palate,
        // alveolar ridge and incisors. The jaw rotates about the rear of
        // the mouth. The tongue deforms with its root, dorsum and blade.
        const float x = float(i) / (cells - 1);
        const float hinge = unit((x - .46f) / .54f);
        const float back = mound(x, .27f, .25f);
        const float palate = mound(x, .59f + .144f * root, .213f);
        const float tip = mound(x, blade, .103f);
        // The mandible carries the lower row and lifts the lip against
        // the upper row. Projection remains independent of beak taper,
        // so a fictional serrated beak can also bite the air stream.
        const float upper = mound(x, .933f, .047f);
        const float lower = mound(x, .966f, .046f);
        const float teeth = mound(x, .964f, .071f);
        const float lips = mound(x, lip, .109f);
        const float rest =
            11.8f + 1.6f * back - 5.4f * mound(x, 0, .16f) - 1.72f * mound(x, .87f, .07f) - 1.9f * lips;
        const float height = rest + (10.2f * root + 7.2f * q(Pharynx)) * back + 15.5f * hinge * q(Jaw) -
                             14.7f * palate * q(Dorsum) - 14.5f * tip * q(Tip) - rise * teeth * q(Teeth) -
                             lips * (14.6f * q(Lips) + 7.3f * rounding) -
                             incisors * (4.1f * upper + 2.5f * lower);
        if (i == cells - 3 || i == cells - 2)
            pose.dentalGap = std::min(pose.dentalGap, unit(height / 16));
        // Hard contact compresses tissue. Its reaction force is projected
        // back onto the muscle coordinates for the next integration step.
        if (height < 0)
        {
            const float reaction = std::max(-.51f, height * .048f);
            load[Jaw] = std::max(load[Jaw], -reaction * hinge * .25f);
            load[Root] = std::max(load[Root], -reaction * back);
            load[Dorsum] = std::min(load[Dorsum], reaction * palate);
            load[Tip] = std::min(load[Tip], reaction * tip);
            load[Teeth] = std::min(load[Teeth], reaction * teeth);
            load[Lips] = std::min(load[Lips], reaction * lips);
        }
        const float width = 21 - 8 * mound(x, 0, .22f) - lips * (6 * rounding + 4 * beak);
        const float opening = .01f * width * std::max(0.f, height);
        const float channels = x >= .37f ? groove * (1 - .40f * incisors * upper) + side : side;
        pose.area[i] = std::max(opening, channels);
        if (pose.area[i] < smallest)
        {
            smallest = pose.area[i];
            obstacle = i;
        }
    }
    pose.place = float(obstacle) / (cells - 1);
    pose.strength = unit(1 - smallest / .86f);
    pose.lips = unit(pose.area.back() / 4);
}

void Mouth::airflow(const Anatomy& a, float dt) noexcept
{
    // A compliant oral cavity fed through the glottis and vented through
    // parallel oral and nasal orifices. For a sharp-edged restriction,
    // Q = Cd A sqrt(2 dp/rho), here in L/s, cm² and kPa with Cd about 0.69.
    const float spread = fibre[Glottis].x;
    const float supply = std::max(0.f, a.pressure * fibre[Breath].x);
    // The vibrating margins and the posterior opening both feed the
    // chamber. The glottal stop closes both. The previous control frame's
    // measured mean excursion keeps this feedback loop causal.
    const float inlet = spread < 0 ? a.valveArea * unit(1 + 1.65f * spread) : a.valveArea + .125f * spread;
    const float oral = pose.area[obstacle];
    const float outlet = oral + .42f * pose.nasal;
    const float eq = supply * inlet * inlet / std::max(.000001f, inlet * inlet + outlet * outlet);
    // A secant of the flow balance around equilibrium gives a stable
    // pressure update even for a wide mouth or a low host sample rate.
    constexpr float discharge = 2.82f, compliance = .00185f; // L/(s cm² sqrt(kPa)), L/kPa
    const float up = std::sqrt(std::max(0.f, supply - chamber)) + std::sqrt(std::max(0.f, supply - eq));
    const float down = std::sqrt(chamber) + std::sqrt(eq);
    const float conductance = discharge * (inlet / std::max(.01f, up) + outlet / std::max(.01f, down));
    chamber += (eq - chamber) * (dt * conductance / (compliance + dt * conductance));
    const float oralFlow = discharge * oral * std::sqrt(chamber);
    pose.flow = discharge * outlet * std::sqrt(chamber);
    pose.pressure = std::max(0.f, supply - chamber);
    pose.voice = unit(1 - 1.68f * std::max(0.f, spread - .084f) + 1.56f * std::min(0.f, spread + .10f));
    // Slow wall distension of a side sac. Its inlet feels both oral back
    // pressure and flow stagnating at the branch. Recoil outlasts the jet.
    const float inflation = unit(.58f * chamber + 9.f * pose.flow * pose.flow);
    expansion += (inflation - expansion) * dt / (dt + (inflation > expansion ? .054f : .135f));
    pose.sacInflation = unit(a.sac) * expansion;
    // Pressure deforms the seal. A lightly supported tongue tip can
    // flutter as pressure accumulates and escapes beneath it.
    const float loadAtSeal = chamber * pose.strength;
    load[Tip] -= loadAtSeal * mound(pose.place, .83f, .16f) * (.042f + .48f * unit(fibre[Laxity].x));
    load[Lips] -= loadAtSeal * mound(pose.place, .99f, .08f) * .063f * (1 - a.beak);
    load[Dorsum] -= loadAtSeal * mound(pose.place, .57f, .19f) * .036f;
    load[Jaw] += .014f * loadAtSeal;

    // No phoneme-specific noise or release envelope. Jet power comes from
    // local pressure loss times volume flow, gated by Reynolds number.
    // The pressure stored behind a stop drives a brief jet when it opens.
    auto turbulence = [](float area, float flow, float pressure)
    {
        float reynolds = 7520 * flow / std::sqrt(std::max(.0001f, area));
        return unit((reynolds - 1550) / 2100) * std::sqrt(pressure * flow);
    };
    const float impact = mound(pose.place, .86f, .115f) * (1 - .38f * a.beak);
    const float roughness = .42f + 1.15f * a.grit;
    const float power = roughness * turbulence(oral, oralFlow, chamber);
    jet = (.061f + .069f * impact) * power;
    // A focused jet from the raised tongue strikes the upper incisors.
    // A broad gap, or a tip beyond the teeth, disperses the jet instead.
    const float aim = unit(fibre[Tip].x) * mound(fibre[Protrude].x, .48f, .43f);
    const float strike = unit(a.teeth) * mound(pose.place, .91f, .135f) * (1 - .68f * pose.dentalGap);
    dentalJet = (.023f + .115f * aim) * strike * unit((.26f - oral) / .17f) * power;
    const float glottalFlow = discharge * inlet * std::sqrt(pose.pressure);
    breath = roughness * .071f * (1 - pose.voice) * turbulence(inlet, glottalFlow, pose.pressure);
    // Eddy turnover scales with jet speed and the inverse hydraulic diameter.
    const float speed = 10 * oralFlow / std::max(.0001f, oral);
    filter = std::clamp(
        (.19f + .22f * impact) * speed * pose.length / (930 * std::sqrt(std::max(.0001f, oral))), .02f, .94f);
}

const Pose& Mouth::advance(const Motor& m, float progress, const Anatomy& a, float dt) noexcept
{
    std::array<float, muscles> drive;
    for (int i = 0; i < muscles; ++i)
        drive[i] = m.drive(Muscle(i), progress);
    const float effort = .72f + .32f * a.diction;
    for (auto i : {Jaw, Root, Dorsum, Tip, Protrude, Round, Lips, Teeth, Velum})
        drive[i] *= effort;
    drive[Jaw] += .50f * (a.jaw - .5f);
    drive[Root] += .57f * (a.tongue - .5f);
    drive[Dorsum] += .22f * (a.tongue - .5f);
    drive[Pharynx] += a.throat - .5f;
    drive[Velum] += a.nasal * .54f;

    constexpr float rate[] = {165, 193, 238, 402, 263, 183, 350, 334, 248, 401, 334, 300, 311, 215, 206};
    static_assert(std::size(rate) == muscles);
    // The vocal tract is already poised to initiate the first sound at
    // note-on. Starting at rest with the first motor drive prevents leakage
    // from a fully open mouth before an initial stop or unvoiced consonant.
    if (fresh)
    {
        for (int i = 0; i < muscles; ++i)
        {
            fibre[i].recruited = drive[i];
            fibre[i].x = drive[i] / (1 + .12f * drive[i] * drive[i]);
        }
    }
    const int steps = std::max(1, int(std::ceil(dt * 1400)));
    for (int j = 0; j < steps; ++j)
    {
        const float lax = unit(fibre[Laxity].x);
        for (int i = 0; i < muscles; ++i)
        {
            const float omega = i == Tip ? rate[i] - 171 * lax : rate[i];
            const float damping = i == Tip ? 1.63f - 1.56f * lax : 1.76f;
            fibre[i].move(drive[i], load[i], omega, damping, dt / steps);
        }
        deform(a);
        airflow(a, dt / steps);
    }

    // Power-normalised scattering. Transmission goes to zero as a
    // section seals, even at full pressure.
    for (int i = 1; i < cells; ++i)
    {
        const float l = pose.area[i - 1], r = pose.area[i];
        const float scale = 1 / std::max(.000001f, l + r);
        nextReflect[i] = (l - r) * scale;
        nextTransmit[i] = 2 * std::sqrt(l * r) * scale;
    }
    const float l = pose.area[port - 1], r = pose.area[port], n = 1.76f * pose.nasal;
    const float norm = 1 / std::max(.000001f, l + r + n);
    nextJunction = {std::sqrt(l * norm), std::sqrt(r * norm), std::sqrt(n * norm)};
    stepTime = std::clamp(pose.length, 11.f, 31.f) / (35000.f * cells);
    // Helmholtz loading of the sac. Use the same internal time step as
    // the tract. Dimensions here are cm, cm² and mL. Sound speed is cm/s.
    const float bladder = unit(a.sac);
    const float neckArea = .12f + .24f * bladder;
    const float volume = 1.4f + bladder * (19.f + 54.f * expansion);
    constexpr float hzScale = 35000.f / (2 * std::numbers::pi_v<float>);
    const float sacHz = hzScale * std::sqrt(neckArea / (1.65f * volume));
    sac.tune(pose.area[sacPort - 1], pose.area[sacPort], stepTime, sacHz, bladder * neckArea, .086f);
    // A longer membrane vibrates more slowly. Distension of the air sac
    // and transglottal pressure both tension the edge.
    const float flap = unit(a.membrane);
    const float membraneHz =
        (1100 - 845 * flap) * std::sqrt(.69f + .44f * pose.pressure + .38f * pose.sacInflation);
    membrane.tune(pose.area[membranePort - 1], pose.area[membranePort], stepTime, membraneHz, 1.18f * flap,
                  .082f);
    if (membrane.coupling == 0)
        flutter = 0;
    pose.membraneMotion = flap * flutter / (.22f + flutter);
    if (fresh)
    {
        reflect = nextReflect;
        transmit = nextTransmit;
        junction = nextJunction;
        fresh = false;
    }
    return pose;
}

float Mouth::propagate(float input) noexcept
{
    random = 1664525u * random + 1013904223u;
    const float white = float(random >> 8) * (2.f / 16777216.f) - 1.f;
    eddy += filter * (white - eddy);
    wind += .32f * (white - wind);
    voiced += .048f * (pose.voice * std::sqrt(pose.pressure) - voiced);
    float incoming = .73f * left[0] + 7.2f * input * voiced + breath * wind;
    float nasalInput = 0;
    // Ease between passive scattering matrices to avoid an instantaneous
    // jump in travelling waves when the final sliver of a seal closes.
    constexpr float alpha = .015f;
    for (int k = 0; k < 3; ++k)
        junction[k] += alpha * (nextJunction[k] - junction[k]);
    const int jetAt = std::min(cells - 1, obstacle + 1);
    for (int i = 1; i < cells; ++i)
    {
        reflect[i] += alpha * (nextReflect[i] - reflect[i]);
        transmit[i] += alpha * (nextTransmit[i] - transmit[i]);
        const float a = right[i - 1], b = left[i];
        float upstream = reflect[i] * a + transmit[i] * b;
        float downstream = transmit[i] * a - reflect[i] * b;
        if (i == port)
        {
            const float p = 2 * (a * junction[0] + b * junction[1] + backward[0] * junction[2]);
            upstream = p * junction[0] - a;
            downstream = p * junction[1] - b;
            nasalInput = p * junction[2] - backward[0];
        }
        left[i - 1] = .9971f * upstream;
        right[i - 1] = incoming;
        incoming = .9971f * downstream + (i == jetAt ? jet * eddy : 0.f);
    }
    // The outgoing waves are now in adjacent cells, including any jet
    // directly at the port. Exchange their energy with the two side loads.
    if (sac.coupling > 0)
        sac.scatter(left[sacPort - 1], right[sacPort]);
    if (membrane.coupling > 0)
    {
        // Compression on the rim adds one-sided viscous loss.
        const float contact = 1.42f * unit(-membrane.x - .08f);
        const float motion = membrane.scatter(left[membranePort - 1], right[membranePort], contact);
        flutter += stepTime * 95.f * (std::abs(motion) - flutter);
    }
    const float lip = right.back();
    if (dentalJet > 0)
    {
        // The small eddies shed at the tooth edge decorrelate from the
        // incident tongue jet. Remove their slowly varying component.
        toothRandom ^= toothRandom << 13;
        toothRandom ^= toothRandom >> 17;
        toothRandom ^= toothRandom << 5;
        const float noise = float(toothRandom >> 8) * (2.f / 16777216.f) - 1.f;
        toothWake += .34f * (noise - toothWake);
        incoming += dentalJet * (noise - toothWake);
    }
    right.back() = incoming;
    mouth += .56f * (lip - mouth);
    left.back() = -.87f * mouth;
    const float nostril = forward.back();
    for (int i = nose - 1; i > 0; --i)
        forward[i] = .987f * forward[i - 1];
    for (int i = 0; i < nose - 1; ++i)
        backward[i] = .987f * backward[i + 1];
    forward.front() = nasalInput;
    backward.back() = -.76f * nostril;
    const float pressure = lip + .88f * nostril;
    const float radiation = pressure - .925f * prev;
    prev = pressure;
    return std::clamp(radiation * 2.65f, -1.5f, 1.5f);
}

float Mouth::process(float feed, float inv) noexcept
{
    // Set propagation speed with a fractional internal clock so changing
    // tract length or host sample rate does not retune the vocal folds.
    const float dt = stepTime;
    phase += inv / dt;
    while (phase >= 1)
    {
        phase -= 1;
        const float x = std::lerp(feed, prior, phase * dt / inv);
        const float next = propagate(x);
        output += std::min(1.f, dt * 54500.f) * (next - output);
    }
    prior = feed;
    dc += inv * 141.f * (output - dc);
    return output - dc;
}
} // namespace helio::tract
