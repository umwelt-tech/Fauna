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

// Build the score off the audio thread. A leading slash accepts phonetic
// overrides, for imaginary words and names outside the dictionary.
bool compile(std::string_view text, Line& result, std::string& why)
{
    if (text.empty())
    {
        result = {};
        why.clear();
        return true;
    }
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
    {
        const auto& e = events[i];
        const bool free = vocalic(e.phone);
        line.motor[i] = instruction(events, i);
        line.cue[i] = {e.ms * (free ? .00136f : .001f), .55f + .51f * e.stress, e.pitch, free ? 1.f : 0.f};
        if (free)
            line.hold = i;
    }
    result = line;
    return true;
}

bool compile(std::string_view text, Sequence& result, std::string& why)
{
    Line annotated;
    if (!compile(text, annotated, why))
        return false;
    result = annotated;
    return true;
}
} // namespace helio::tract
