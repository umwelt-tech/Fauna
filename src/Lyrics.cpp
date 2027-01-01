#include "Lyrics.h"
#include "AnatomyData.h"
#include <cassert>
#include <cctype>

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
    // built once, only on the first use of the optional lyrics command.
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
// such as read(1) or read(2) always wins. Phones mode remains authoritative.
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
        why = "Use a short lyric of up to 240 characters.";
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
struct Shape
{
    float logArea[knots];
    float extension;
};
constexpr Shape shape[] = {
#include "VocalShapes.inc"
};
static_assert(std::size(shape) == vowels);
float smooth(float x)
{
    x = std::clamp(x, 0.f, 1.f);
    return x * x * (3 - 2 * x);
}
float mound(float x, float centre, float radius)
{
    float u = (x - centre) / radius;
    return std::max(0.f, 1 - u * u);
}
} // namespace

Pose pose(int phone, int base, float progress, float horiz, float throat, float jaw)
{
    Pose a;
    a.phone = phone;
    constexpr int start[] = {AA, AA, AO, EH, AO}, finish[] = {IH, UH, IH, IY, UW};
    if (vocalic(phone))
        base = phone;
    int vowel = base >= AY ? start[base - AY] : base;
    float travel = phone >= AY ? smooth((progress - .17f) / .76f) : 0;
    if (phone >= AY)
        a.pressure *= 1 - travel * .23f;
    auto seal = [&](float point, float amount)
    {
        a.strength = amount;
        a.place = point;
    };
    auto jet = [&](float point, float amplitude, float brightness, bool voiced)
    {
        seal(point, .78f);
        a.hiss = amplitude;
        a.colour = brightness;
        a.voice = voiced ? .31f : 0;
    };
    switch (phone)
    {
    case M:
    case N:
    case NG:
        seal(phone == M ? .998f : phone == N ? .82f : .6f, 1);
        a.nasal = 1;
        a.pressure *= .60f;
        a.air = .005f;
        a.buzz = .82f;
        break;
    case L:
        seal(.82f, .61f);
        break;
    case Rr:
        vowel = ER;
        break;
    case W:
        vowel = UW;
        seal(.993f, .29f);
        a.pressure *= .51f;
        break;
    case Yy:
        vowel = IY;
        seal(.72f, .43f);
        a.pressure *= .67f;
        break;
    case H:
        a.voice = .12f;
        a.air = .24f;
        break;
    case F:
    case V:
        jet(.977f, phone == V ? .081f : .19f, .85f, phone == V);
        break;
    case TH:
    case DH:
        jet(.922f, phone == DH ? .065f : .182f, .76f, phone == DH);
        break;
    case S:
    case Z:
        jet(.901f, phone == Z ? .61f : 1.15f, .99f, phone == Z);
        break;
    case SH:
    case ZH:
        jet(.836f, phone == ZH ? .63f : 1.22f, .71f, phone == ZH);
        break;
    case KH:
        jet(.59f, .66f, .16f, false);
        break;
    case P:
    case B:
    case T:
    case D:
    case K:
    case G:
    case CH:
    case JH:
    {
        bool voiced = (phone - P) % 2 == 1, lip = phone == P || phone == B, back = phone == K || phone == G;
        bool affricate = phone == CH || phone == JH;
        // Close, build pressure, release into the front cavity, aspirate.
        float x = progress - (affricate ? .36f : voiced ? .75f : .61f);
        float release = smooth(x * 13);
        seal(lip ? .995f : back ? .59f : affricate ? .835f : .898f, 1 - release * (affricate ? .22f : .96f));
        a.burst = x < 0 ? 0 : std::exp(-x * 13.f) * (lip ? .35f : back ? 1.12f : 1.39f) * (voiced ? .63f : 1);
        a.colour = lip ? .24f : back ? .48f : affricate ? .56f : .88f;
        a.hiss = affricate ? (voiced ? .64f : 1.11f) * release : 0;
        a.air = affricate ? 0 : (voiced ? .045f : .256f) * release;
        a.voice = voiced ? .29f + .14f * release : 0;
        a.buzz = voiced ? 1.33f * (1 - release) : 0;
        break;
    }
    case FLAP:
        seal(.815f, smooth((.39f - std::abs(.44f - progress)) * 6));
        break;
    case TRILL:
        seal(.816f, .76f + .23f * std::sin(6.2831853f * 5.f * progress));
        break;
    case GLOTTAL:
        a.voice = 0;
        a.pressure = 0;
        break;
    case INHALE:
        a.voice = 0;
        a.air = .48f;
        vowel = AX;
        break;
    case REST:
        a.voice = 0;
        a.pressure = 0;
        break;
    default:
        break;
    }

    int goal = phone >= AY ? finish[phone - AY] : vowel;
    a.length = 17.5f * (1 + std::lerp(shape[vowel].extension, shape[goal].extension, travel));
    float logArea[knots];
    for (int i = 0; i < knots; ++i)
    {
        float x = i / float(knots - 1);
        float collar = mound(x, .091f, .136f);
        float tongue = mound(x, .61f + .18f * horiz, .33f);
        float tip = mound(x, .846f, .14f);
        float lips = mound(x, 1.f, .162f);
        float back = mound(x, .279f, .272f);
        float mouth = mound(x, .816f, .46f);
        float primary = std::lerp(shape[vowel].logArea[i], shape[goal].logArea[i], travel);
        logArea[i] = primary + .76f * throat * back + .78f * jaw * mouth +
                     horiz * (.62f * back - .68f * mouth - .4f * tongue);
    }
    a.opening = 1;
    for (int i = 0; i < cells; ++i)
    {
        float x = i / float(cells - 1), u = x * (knots - 1);
        int left = std::min(knots - 2, int(u));
        float size =
            std::exp(std::clamp(std::lerp(logArea[left], logArea[left + 1], u - left), -6.5f, 2.85f));
        if (a.strength > 0)
        {
            float distance = std::abs(x - a.place);
            float closure = 1 - smooth((distance - .023f) / .069f);
            float opening = 1 - a.strength * closure;
            size *= opening * opening;
        }
        a.area[i] = std::max(.00008f, size);
        a.opening = std::min(a.opening, size * 8);
    }
    return a;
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
        why = "Use up to 240 characters.";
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
            int id = find(token);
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
        {
            if (line.syllables > 0)
            {
                int a = i;
                // Keep word-final consonants in the preceding syllable.
                while (a > 0 && !vocalic(notes[a - 1].phone) && !notes[a - 1].edge &&
                       notes[a - 1].phone != REST)
                    --a;
                line.onset[line.syllables] = a;
            }
            ++line.syllables;
        }
        line.event[line.size++] = n;
    }
    if (!seen)
    {
        why = "Add a voiced sound or consonant.";
        return false;
    }
    line.syllables = std::max(1, line.syllables);
    line.onset[line.syllables] = line.size;
    result = line;
    return true;
}

void Mouth::shape(const Pose& p) noexcept
{
    aim = p;
    if (fresh)
    {
        current = p;
        area = p.area;
    }
    // Smooth areas before computing the junction coefficients. A narrowing
    // shouldn't momentarily create two unrelated tube cross sections.
    for (int i = 0; i < cells; ++i)
        area[i] += .15f * (p.area[i] - area[i]);
    for (int i = 1; i < cells; ++i)
        target[i] = (area[i - 1] - area[i]) / (area[i - 1] + area[i]);
    if (fresh)
        k = target;
    fresh = false;
}

float Mouth::propagate(float input, float dt) noexcept
{
    // Travelling pressure waves in 32 oral cells and a side branch to the nose.
    const float alpha = std::min(1.f, dt * 570.f);
    auto smooth = [&](float& v, float goal) { v += alpha * (goal - v); };
    smooth(current.nasal, aim.nasal);
    smooth(current.pressure, aim.pressure);
    smooth(current.voice, aim.voice);
    smooth(current.hiss, aim.hiss);
    smooth(current.burst, aim.burst);
    smooth(current.air, aim.air);
    smooth(current.buzz, aim.buzz);
    random = 1664525u * random + 1013904223u;
    const float wind = float(random >> 8) * (2.f / 16777216.f) - 1.f;
    noise += .24f * (wind - noise);
    const float jet = (wind - noise) * aim.colour + noise * (1 - aim.colour);
    low += .042f * (input - low);
    float incoming = std::clamp(
        .73f * left[0] + current.pressure * (input * current.voice + current.air * .125f * wind), -2.f, 2.f);
    const float spit = .114f * (current.hiss + 1.27f * current.burst) * jet;
    int jetAt = std::clamp(int(aim.place * (cells - 1)) + 1, 1, cells - 1);
    float nasalInput = 0;
    for (int i = 1; i < cells; ++i)
    {
        float a = right[i - 1], b = left[i];
        k[i] += alpha * (target[i] - k[i]);
        float pressure = a + b + k[i] * (a - b);
        if (i == port)
        {
            const float branch = 1.76f * current.nasal;
            const float total = area[i - 1] + area[i] + branch;
            pressure = 2 * (area[i - 1] * a + area[i] * b + branch * backward[0]) / total;
            nasalInput = pressure - backward[0];
        }
        left[i - 1] = .9971f * (pressure - a);
        right[i - 1] = incoming;
        incoming = .9971f * (pressure - b) + (i == jetAt ? spit : 0.f);
    }
    float lip = right.back();
    right.back() = incoming;
    mouth += .56f * (lip - mouth);
    left.back() = -.87f * mouth;
    float nostril = forward.back();
    for (int i = nose - 1; i > 0; --i)
        forward[i] = .987f * forward[i - 1];
    for (int i = 0; i < nose - 1; ++i)
        backward[i] = .987f * backward[i + 1];
    forward.front() = nasalInput;
    backward.back() = -.76f * nostril;
    float pressure = lip + .54f * nostril * current.nasal + .39f * current.buzz * low;
    float radiation = pressure - .925f * prev;
    prev = pressure;
    return std::clamp(radiation * 2.65f, -1.5f, 1.5f);
}

float Mouth::process(float feed, float inv) noexcept
{
    // Set propagation speed with a fractional internal clock so changing
    // tract length or host sample rate does not retune the vocal folds.
    float dt = std::clamp(aim.length, 11.f, 31.f) / (35000.f * cells);
    phase += inv / dt;
    while (phase >= 1)
    {
        phase -= 1;
        float x = std::lerp(feed, prior, phase * dt / inv);
        float next = propagate(x, dt);
        output += std::min(1.f, dt * 54500.f) * (next - output);
    }
    prior = feed;
    dc += inv * 141.f * (output - dc);
    return output - dc;
}
} // namespace helio::tract
