#include "Plugin.h"
#include "AnatomyData.h"
#include <juce_opengl/juce_opengl.h>
namespace fauna
{
namespace ui
{
using namespace juce;
using C = juce::Colour;
using G = juce::Graphics;
using R = Rectangle<float>;
using PointF = Point<float>;
const C bg{0xff091215}, surface{0xff101e23}, edge{0xff283b40}, raised{0xff192c30}, mint{0xff77edd2},
    gold{0xfff6be83}, ink{0xffeff7f2}, dim{0xff9cb3b7}, faint{0xff749095}, rose{0xffff9981};
constexpr int W = 1360, H = 850;
constexpr float pi = MathConstants<float>::pi;
Font font(float size, bool bold = false)
{
    return Font(FontOptions(size, bold ? Font::bold : Font::plain));
}
void label(G& g, const String& s, R r, float size, C c, int align = Justification::centredLeft,
           bool bold = false)
{
    g.setColour(c);
    g.setFont(font(size, bold));
    g.drawText(s, r, Justification(align), true);
}
void plate(G& g, R r, C fill = surface, float radius = 11)
{
    g.setColour(fill);
    g.fillRoundedRectangle(r, radius);
    g.setColour(edge);
    g.drawRoundedRectangle(r.reduced(.5f), radius, 1);
}
String valueText(int id, float v)
{
    const auto& p = dials[id];
    if (p.hi == 1 && p.lo == 0)
        return String(roundToInt(v * 100)) + "%";
    return String(v, p.step == 1 ? 0 : p.step >= .1f || id == Speed ? 1 : 2) + String::fromUTF8(p.unit);
}
struct Skin : LookAndFeel_V4
{
    Skin()
    {
        setColour(ComboBox::backgroundColourId, raised);
        setColour(ComboBox::textColourId, ink);
        setColour(ComboBox::outlineColourId, edge);
        setColour(ComboBox::arrowColourId, mint);
        setColour(PopupMenu::backgroundColourId, surface);
        setColour(PopupMenu::textColourId, ink);
        setColour(PopupMenu::highlightedBackgroundColourId, C(0xff21524e));
        setColour(TextEditor::backgroundColourId, bg);
        setColour(TextEditor::textColourId, ink);
        setColour(TextEditor::outlineColourId, edge);
        setColour(TextEditor::focusedOutlineColourId, mint);
        setColour(ScrollBar::thumbColourId, edge.brighter(.25f));
        setColour(CaretComponent::caretColourId, mint);
        setColour(TooltipWindow::backgroundColourId, raised);
        setColour(TooltipWindow::textColourId, ink);
    }
    Font getComboBoxFont(ComboBox&) override { return font(15, true); }
    Font getPopupMenuFont() override { return font(15); }
    void drawButtonBackground(G& g, Button& b, const C&, bool hot, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced(.5f);
        C c = b.getToggleState() ? mint : hot ? edge : raised;
        g.setColour(down ? c.darker(.2f) : c);
        g.fillRoundedRectangle(r, 6);
    }
    void drawButtonText(G& g, TextButton& b, bool, bool) override
    {
        label(g, b.getButtonText(), b.getLocalBounds().toFloat(), 15, b.getToggleState() ? bg : ink,
              Justification::centred, true);
    }
};
struct Knob final : Component, SettableTooltipClient
{
    Instrument& inst;
    int id = -1;
    float last = -99, begin = 0;
    C accent = mint;
    explicit Knob(Instrument& i) : inst(i) { setMouseCursor(MouseCursor::UpDownResizeCursor); }
    void bind(int next, C c = mint)
    {
        id = next;
        accent = c;
        setVisible(id >= 0);
        if (id < 0)
            return;
        setTitle(dials[id].label);
        setComponentID(dials[id].id);
        setTooltip(String(dials[id].label) +
                   "   ·   Drag vertically. Shift for fine control. Double-click to reset.");
        last = inst.get(id);
        repaint();
    }
    void sync()
    {
        if (id >= 0 && inst.get(id) != last)
        {
            last = inst.get(id);
            repaint();
        }
    }
    void mouseDown(const MouseEvent&) override
    {
        begin = inst.params[id]->getValue();
        inst.params[id]->beginChangeGesture();
    }
    void mouseDrag(const MouseEvent& e) override
    {
        inst.params[id]->setValueNotifyingHost(
            jlimit(0.f, 1.f, begin - e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.f : 142.f)));
        sync();
    }
    void mouseUp(const MouseEvent&) override { inst.params[id]->endChangeGesture(); }
    void mouseDoubleClick(const MouseEvent&) override
    {
        inst.set(id, dials[id].initial);
        sync();
    }
    void mouseWheelMove(const MouseEvent&, const MouseWheelDetails& wheel) override
    {
        const auto& d = dials[id];
        inst.set(id, std::clamp(last + std::copysign(std::max(d.step, (d.hi - d.lo) / 60.f), wheel.deltaY),
                                d.lo, d.hi));
        sync();
    }
    void paint(G& g) override
    {
        if (id < 0)
            return;
        float w = getWidth(), h = getHeight(), x = w * .5f, y = h * .44f;
        bool mini = h < 84;
        float r = mini ? 16 : 26;
        auto angle = std::lerp(-2.37f, 2.37f, inst.params[id]->getValue());
        auto arc = [&](float end, C c, float width)
        {
            Path a;
            a.addCentredArc(x, y, r + 5, r + 5, 0, -2.37f, end, true);
            g.setColour(c);
            g.strokePath(a, PathStrokeType(width, PathStrokeType::curved, PathStrokeType::rounded));
        };
        arc(2.37f, edge, 3.4f);
        arc(angle, accent, 3.1f);
        g.setColour(bg);
        g.fillEllipse(x - r - 1, y - r + 1, r * 2 + 2, r * 2 + 3);
        ColourGradient grad(C(0xff40555a), x - r * .45f, y - r, C(0xff0b1419), x + r * .32f, y + r, false);
        grad.addColour(.36, C(0xff21363a));
        g.setGradientFill(grad);
        g.fillEllipse(x - r, y - r, 2 * r, 2 * r);
        g.setColour(ink.withAlpha(.2f));
        g.drawEllipse(x - r, y - r, 2 * r, 2 * r, 1);
        g.setColour(accent);
        g.drawLine(x + std::sin(angle) * r * .49f, y - std::cos(angle) * r * .49f,
                   x + std::sin(angle) * (r - 3), y - std::cos(angle) * (r - 3), 2.5f);
        label(g, valueText(id, last), {0, y + r + 3, w, 18}, 13, accent, Justification::centred, true);
        if (!mini)
            label(g, dials[id].label, {0, 0, w, 19}, 15, ink, Justification::centred, true);
    }
};
struct Photo
{
    int start, bytes, id, record, focus;
    const char *credit, *taxon, *license;
};
constexpr Photo photos[] = {
#include "../sound/Wildlife.inc"
};
static_assert(std::size(photos) == helio::fauna::human);
struct Portrait : Component, SettableTooltipClient
{
    int id = -1;
    Image photo;
    void load(int x)
    {
        if (id == x)
            return;
        id = x;
        if (id < helio::fauna::human)
        {
            auto& p = photos[id];
            photo = ImageFileFormat::loadFrom(AnatomyData::Wildlife_bin + p.start, p.bytes);
            setTooltip(String::fromUTF8(p.credit) + "   ·   iNaturalist #" + String(p.id) + "   ·   " +
                       p.license);
        }
        else
        {
            photo = {};
            setTooltip("Homo sapiens");
        }
        repaint();
    }
    void paint(G& g) override
    {
        if (id < 0)
            return;
        auto r = getLocalBounds().toFloat();
        Path clip;
        clip.addRoundedRectangle(r, 11);
        g.reduceClipRegion(clip);
        g.fillAll(raised);
        if (photo.isValid())
        {
            const auto& p = photos[id];
            float scale = std::max(r.getWidth() / photo.getWidth(), r.getHeight() / photo.getHeight());
            g.drawImageTransformed(photo, AffineTransform::scale(scale).translated(
                                              (r.getWidth() - photo.getWidth() * scale) * .5f,
                                              (r.getHeight() - photo.getHeight() * scale) * p.focus * .01f));
        }
        else
        {
            // Sagittal profile and the outgoing pressure train.
            Path outline;
            outline.startNewSubPath(42, 202);
            outline.cubicTo(102, 146, 11, 74, 101, 31);
            outline.cubicTo(174, -2, 227, 47, 215, 84);
            outline.lineTo(237, 115);
            outline.lineTo(217, 121);
            outline.lineTo(218, 131);
            outline.lineTo(204, 136);
            outline.lineTo(215, 141);
            outline.lineTo(209, 148);
            outline.quadraticTo(215, 172, 183, 166);
            outline.quadraticTo(163, 166, 159, 211);
            for (int i = 0; i < 16; ++i)
            {
                g.setColour(mint.withAlpha(.72f - i * .041f));
                g.strokePath(outline, PathStrokeType(1.4f), AffineTransform::translation(-i * 4.f, i * .9f));
            }
            for (int i = 0; i < 10; ++i)
            {
                g.setColour(gold);
                g.fillRoundedRectangle(232 + i * 7, 135 - 4 - 15 * std::abs(std::sin(i * .75f)), 3,
                                       8 + 30 * std::abs(std::sin(i * .75f)), 1.5f);
            }
        }
        g.setGradientFill(ColourGradient(bg.withAlpha(.0f), 0, 74, bg, 0, r.getBottom() - 18, false));
        g.fillRect(r);
        const auto& a = helio::fauna::animal(id);
        label(g, String(a.family).toUpperCase(), {17, 153, 275, 20}, 12, mint, Justification::centredLeft,
              true);
        label(g, id < 40 ? String::fromUTF8(photos[id].taxon) : String("Homo sapiens"), {17, 174, 275, 22},
              17, ink);
        label(g,
              id < 40 ? String::fromUTF8(photos[id].credit) + "   /   " + photos[id].license
                      : String("Primates   /   human voice"),
              {17, 199, 282, 18}, 12, dim);
    }
};
#include "Sculpt.inc"
struct Panel final : Component, ListBoxModel, Timer
{
    Instrument& s;
    Portrait portrait;
    Sculpt sculpt;
    ListBox list{"Presets", this};
    TextEditor search, lyrics;
    ComboBox group, species, vowel, partner;
    TextButton load{"Open"}, save{"Save"}, back{String::fromUTF8("‹")}, next{String::fromUTF8("›")},
        preview{"Audition"}, stop{"Stop"}, apply{"Apply"}, rewind{"Restart"};
    std::array<TextButton, 5> mode;
    std::array<TextButton, 4> tab;
    std::vector<std::unique_ptr<Knob>> knobs;
    Knob gain;
    MidiKeyboardComponent keyboard;
    std::vector<int> rows;
    std::unique_ptr<FileChooser> chooser;
    uint32_t version = 0;
    int section = 0, current = -1, program = -1;
    bool pending = false, following = false, modified = false;
    Patch reference{};
    String message;
    helio::tract::Line score;
    Display meter;

    Panel(Instrument& processor)
        : s(processor), sculpt(s), gain(s), keyboard(s.keyboard, MidiKeyboardComponent::horizontalKeyboard)
    {
        setSize(W, H);
        auto add = [&](Component& c, int x, int y, int w, int h)
        {
            addAndMakeVisible(c);
            c.setBounds(x, y, w, h);
            c.setWantsKeyboardFocus(false);
        };
        add(portrait, 270, 88, 309, 268);
        add(sculpt, 592, 88, 749, 268);
        add(search, 32, 135, 207, 34);
        search.setWantsKeyboardFocus(true);
        search.setComponentID("search");
        search.setTextToShowWhenEmpty("Find a voice or sound", dim);
        search.onTextChange = [this] { filter(); };
        search.onReturnKey = [this]
        {
            filter();
            if (!rows.empty())
                recall(rows.front());
        };
        add(group, 32, 178, 207, 33);
        group.addItem("All collections", 1);
        for (int i = 0; i < 8; ++i)
            group.addItem(banks[i], i + 2);
        group.setSelectedId(1, dontSendNotification);
        group.onChange = [this] { filter(); };
        add(list, 26, 223, 222, 595);
        list.setRowHeight(49);
        list.setOutlineThickness(0);
        list.setColour(ListBox::backgroundColourId, surface);
        list.getViewport()->setScrollBarThickness(6);
        list.setComponentID("presets");
        add(load, 755, 20, 75, 35);
        add(save, 839, 20, 75, 35);
        add(back, 270, 19, 41, 38);
        add(next, 687, 19, 41, 38);
        add(preview, 947, 19, 108, 38);
        add(stop, 1063, 19, 64, 38);
        preview.setComponentID("preview");
        back.onClick = [this] { step(-1); };
        next.onClick = [this] { step(1); };
        preview.onClick = [this]
        {
            s.preview = !s.preview.load();
            sync();
        };
        stop.onClick = [this]
        {
            s.preview = false;
            s.stop = true;
            sync();
        };
        stop.setTooltip("Stop all voices and reset the lyric cursor.");
        load.onClick = [this] { file(false); };
        save.onClick = [this] { file(true); };
        add(gain, 1264, 2, 72, 68);
        gain.bind(Volume, gold);
        add(species, 284, 307, 281, 36);
        add(partner, 294, 618, 221, 38);
        add(vowel, 1176, 386, 144, 34);
        for (int i = 0; i < helio::fauna::count; i++)
        {
            auto name = String(helio::fauna::animal(i).name);
            species.addItem(name, i + 1);
            partner.addItem(name, i + 1);
        }
        for (int i = 0; i < helio::tract::vowels; i++)
        {
            const auto& p = helio::tract::phones[i];
            vowel.addItem(String(p.code).toUpperCase() + "   " + String(p.hint), i + 1);
        }
        species.setComponentID("species");
        species.onChange = [this]
        {
            s.set(Species, species.getSelectedItemIndex());
            sync();
        };
        partner.onChange = [this] { s.set(Partner, partner.getSelectedItemIndex()); };
        vowel.onChange = [this]
        {
            s.set(Vowel, vowel.getSelectedItemIndex());
            if (int(s.get(Mode)) != Song)
                s.set(Mode, Song);
            if (s.get(SpeechMix) < .35f)
                s.set(SpeechMix, .75f);
            sync();
        };
        for (int i = 0; i < 5; ++i)
        {
            auto& b = mode[i];
            add(b, 291 + 97 * i, 386, 91, 34);
            b.setButtonText(modes[i]);
            b.setComponentID("mode" + String(i));
            b.onClick = [this, i]
            {
                s.set(Mode, i);
                s.resetKeys = true;
                sync();
            };
        }
        add(lyrics, 291, 432, 814, 37);
        lyrics.setWantsKeyboardFocus(true);
        lyrics.setComponentID("lyrics");
        lyrics.setFont(font(19));
        lyrics.setIndents(10, 8);
        lyrics.setInputRestrictions(240);
        lyrics.setTextToShowWhenEmpty("English lyrics or / followed by phonemes", dim);
        lyrics.onTextChange = [this]
        {
            message.clear();
            pending = true;
            apply.setToggleState(true, dontSendNotification);
            repaint();
        };
        lyrics.onReturnKey = [this] { submit(); };
        lyrics.onEscapeKey = [this] { resetText(); };
        add(apply, 1116, 432, 93, 37);
        add(rewind, 1217, 432, 103, 37);
        apply.setComponentID("apply");
        apply.onClick = [this] { submit(); };
        rewind.onClick = [this] { s.resetKeys = true; };
        rewind.setTooltip("Return to the first syllable on the next note.");
        const char* sections[] = {"Anatomy", "Expression", "Character", "Duet"};
        for (int i = 0; i < 4; ++i)
        {
            auto& b = tab[i];
            add(b, 290 + i * 133, 547, 126, 33);
            b.setButtonText(sections[i]);
            b.setComponentID("page" + String(i));
            b.onClick = [this, i] { page(i); };
        }
        for (int i = 0; i < 9; i++)
        {
            knobs.push_back(std::make_unique<Knob>(s));
            addAndMakeVisible(*knobs.back());
        }
        add(keyboard, 284, 744, 1040, 73);
        keyboard.setAvailableRange(36, 95);
        keyboard.setLowestVisibleKey(36);
        keyboard.setKeyWidth(1040.f / 35);
        keyboard.setScrollButtonsVisible(false);
        keyboard.setOctaveForMiddleC(4);
        keyboard.setColour(MidiKeyboardComponent::whiteNoteColourId, C(0xffdfeae6));
        keyboard.setColour(MidiKeyboardComponent::blackNoteColourId, bg);
        keyboard.setColour(MidiKeyboardComponent::keyDownOverlayColourId, mint);
        keyboard.setColour(MidiKeyboardComponent::mouseOverKeyOverlayColourId, mint.withAlpha(.38f));
        keyboard.setWantsKeyboardFocus(true);
        keyboard.setKeyPressBaseOctave(5);
        page(0);
        filter();
        sync();
        startTimerHz(24);
    }
    ~Panel() override
    {
        stopTimer();
        s.preview = false;
        list.setModel(nullptr);
    }
    void step(int shift)
    {
        if (rows.empty())
            return;
        auto it = std::find(rows.begin(), rows.end(), s.getCurrentProgram());
        int i = it == rows.end() ? 0 : int(it - rows.begin()) + shift;
        recall(rows[size_t(i + int(rows.size())) % rows.size()]);
    }
    void submit()
    {
        message.clear();
        if (s.writeLine(lyrics.getText(), message))
        {
            if (int(s.get(Mode)) < Lyrics)
                s.set(Mode, Lyrics);
            sync();
            if (keyboard.isShowing())
                keyboard.grabKeyboardFocus();
        }
        repaint();
    }
    void resetText()
    {
        message.clear();
        pending = false;
        apply.setToggleState(false, dontSendNotification);
        auto text = s.readLine();
        lyrics.setText(text, false);
        std::string why;
        helio::tract::compile(text.toStdString(), score, why);
        repaint();
    }
    void recall(int index)
    {
        s.setCurrentProgram(index);
        sync();
    }
    void filter()
    {
        following = true;
        rows.clear();
        auto term = search.getText().trim();
        int which = group.getSelectedId() - 2;
        for (int i = 0; i < total; ++i)
        {
            auto& a = library()[i];
            if (which >= 0 && a.collection != which)
                continue;
            auto& spec = helio::fauna::animal(int(a.p[Species]));
            if (term.isEmpty() || term == String(i + 1) ||
                (s.getProgramName(i) + " " + a.words + " " + spec.family).containsIgnoreCase(term))
                rows.push_back(i);
        }
        list.updateContent();
        showSelection();
        list.repaint();
        repaint();
    }
    void showSelection()
    {
        auto x = std::find(rows.begin(), rows.end(), s.getCurrentProgram());
        following = true;
        if (x != rows.end())
        {
            int n = int(x - rows.begin());
            list.selectRow(n);
            list.scrollToEnsureRowIsOnscreen(n);
        }
        else
            list.deselectAllRows();
        following = false;
    }
    int getNumRows() override { return int(rows.size()); }
    void selectedRowsChanged(int row) override
    {
        if (!following && isPositiveAndBelow(row, int(rows.size())))
            recall(rows[row]);
    }
    void listBoxItemClicked(int row, const MouseEvent&) override
    {
        if (isPositiveAndBelow(row, int(rows.size())) && rows[row] != program)
            recall(rows[row]);
    }
    void listBoxItemDoubleClicked(int row, const MouseEvent&) override
    {
        if (isPositiveAndBelow(row, int(rows.size())))
            recall(rows[row]);
    }
    void paintListBoxItem(int row, G& g, int w, int h, bool selected) override
    {
        if (!isPositiveAndBelow(row, int(rows.size())))
            return;
        int i = rows[row];
        const auto& a = library()[i];
        float width = w;
        if (selected)
        {
            g.setColour(C(0xff1e413f));
            g.fillRoundedRectangle(3, 1, width - 7, h - 2, 7);
        }
        String title = a.name;
        String detail =
            title.contains(" - ") ? title.fromFirstOccurrenceOf(" - ", false, false) : String("Pair");
        title = title.upToFirstOccurrenceOf(" - ", false, false);
        label(g, title, {13, 4, width - 58, 21}, 15, selected ? mint : ink, Justification::centredLeft, true);
        label(g, String(i + 1).paddedLeft('0', 3), {width - 45, 4, 33, 21}, 12, selected ? mint : faint,
              Justification::centredRight);
        label(g, String(banks[a.collection]) + "   ·   " + detail, {13, 24, width - 23, 20}, 13,
              selected ? ink : dim);
    }
    void page(int n)
    {
        section = n;
        static constexpr int contents[4][9] = {
            {Body, Material, Stretch, Closure, Length, Throat, Tongue, Gape, Nose},
            {Effort, Air, Attack, Tail, Feeling, Drift, Vibrato, Speed, Pace},
            {SpeechMix, Colour, Field, Depth, Focus, Roughness, Grit, Resonance, Register},
            {Blend, Duet, Interval, Width, Twin, -1, -1, -1, -1}};
        for (int i = 0; i < 4; i++)
            tab[i].setToggleState(i == n, dontSendNotification);
        partner.setVisible(n == 3);
        for (int i = 0; i < 9; i++)
        {
            knobs[i]->bind(contents[n][i], n == 3 ? gold : mint);
            knobs[i]->setBounds(n == 3 ? 549 + i * 155 : 282 + i * 116, 591, n == 3 ? 147 : 112, 119);
        }
        repaint();
    }
    void sync()
    {
        auto rev = s.revision.load();
        if (rev != version)
        {
            version = rev;
            program = s.getCurrentProgram();
            resetText();
            showSelection();
            reference = library()[program].p;
        }
        auto patch = s.snapshot();
        bool dirty = lyrics.getText() != String(library()[program].words);
        for (int i = 0; i < N; i++)
            dirty |= std::abs(patch[i] - reference[i]) > dials[i].step * .501f + .00001f;
        if (dirty != modified)
        {
            modified = dirty;
            repaint(318, 5, 365, 58);
        }
        int idx = int(s.get(Species));
        portrait.load(idx);
        species.setSelectedItemIndex(idx, dontSendNotification);
        vowel.setSelectedItemIndex(int(s.get(Vowel)), dontSendNotification);
        partner.setSelectedItemIndex(int(s.get(Partner)), dontSendNotification);
        int m = int(s.get(Mode));
        if (current != m)
        {
            current = m;
            for (int i = 0; i < 5; ++i)
                mode[i].setToggleState(i == m, dontSendNotification);
            repaint();
        }
        for (auto& k : knobs)
            k->sync();
        gain.sync();
        preview.setToggleState(s.preview.load(), dontSendNotification);
        preview.setButtonText(s.preview ? "Playing" : "Audition");
        auto d = s.display();
        if (d.cursor != meter.cursor || d.active != meter.active)
            repaint(270, 465, 1071, 60);
        meter = d;
        sculpt.update(meter);
        repaint(1131, 6, 124, 65);
    }
    void timerCallback() override { sync(); }
    void file(bool writing)
    {
        if (writing && pending)
        {
            submit();
            if (pending)
                return;
        }
        int flags = writing ? FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting
                            : FileBrowserComponent::openMode;
        chooser = std::make_unique<FileChooser>(writing ? "Save a Fauna voice" : "Open a Fauna voice",
                                                File::getSpecialLocation(File::userDocumentsDirectory),
                                                "*.fauna", false);
        chooser->launchAsync(flags | FileBrowserComponent::canSelectFiles,
                             [safe = Component::SafePointer<Panel>(this), writing](const FileChooser& dialog)
                             {
                                 if (!safe)
                                     return;
                                 auto file = dialog.getResult();
                                 if (file == File{})
                                     return;
                                 if (writing)
                                 {
                                     if (!file.hasFileExtension("fauna"))
                                         file = file.withFileExtension("fauna");
                                     if (!file.replaceWithText(safe->s.encode()))
                                         safe->message = "Could not write the voice file.";
                                 }
                                 else if (file.getSize() > 65536 || !safe->s.decode(file.loadFileAsString()))
                                     safe->message =
                                         "Could not read this Fauna voice. Your sound is unchanged.";
                                 else
                                     safe->sync();
                                 safe->repaint();
                             });
    }
    void paint(G& g) override
    {
        g.fillAll(bg);
        g.setColour(surface);
        g.fillRect(0, 0, W, 74);
        g.setColour(edge);
        g.drawHorizontalLine(74, 0, W);
        for (int i = 0; i < 9; ++i)
        {
            float h = 8 + 32 * std::pow(std::sin((i + 1) * pi / 10), 2.f);
            g.setColour(i == 7 ? gold : mint);
            g.fillRoundedRectangle(25.f + i * 5, 36 - h / 2 + 6 * std::sin(i * 1.5f), 3.3f, h, 1.65f);
        }
        label(g, "Fauna", {83, 6, 155, 40}, 34, ink, Justification::centredLeft, true);
        label(g, "UMWELT TECHNOLOGIES", {85, 44, 170, 18}, 12, dim, Justification::centredLeft, true);
        if (program >= 0)
        {
            auto& pr = library()[program];
            label(g,
                  String(banks[pr.collection]).toUpperCase() + "   /   " +
                      String(program + 1).paddedLeft('0', 3) + (modified ? "   /   EDITED" : ""),
                  {330, 12, 345, 19}, 12, gold, Justification::centredLeft, true);
            label(g, pr.name, {329, 29, 350, 32}, 20, ink, Justification::centredLeft, true);
        }
        float amount = std::sqrt(std::max(0.f, s.peak.load()));
        for (int j = 0; j < 17; j++)
        {
            g.setColour(j < amount * 17 ? (j > 13 ? gold : mint) : edge);
            g.fillRoundedRectangle(1150 + 6 * j, 26, 4, 11, 1);
        }
        label(g, String(meter.active) + " VOICES", {1149, 40, 113, 17}, 12, dim);
        plate(g, {17, 88, 238, 744});
        label(g, "LIBRARY", {33, 98, 144, 30}, 15, ink, Justification::centredLeft, true);
        label(g, String(int(rows.size())), {180, 98, 57, 30}, 15, mint, Justification::centredRight, true);
        if (rows.empty())
            label(g, "No matching sounds", {30, 240, 206, 32}, 15, dim, Justification::centred);
        plate(g, {270, 370, 1071, 151});
        plate(g, {270, 534, 1071, 183});
        plate(g, {270, 730, 1071, 102});
        const char* hints[] = {"Natural gesture on C4", "Hold the MIDI pitch", "Loop a line on a held key",
                               "One syllable per note", "Follow spoken inflection"};
        if (current >= 0)
            label(g, hints[current], {796, 386, 281, 34}, 15, dim);
        label(g, "VOWEL", {1101, 386, 63, 34}, 13, dim, Justification::centredLeft, true);
        if (message.isNotEmpty())
            label(g, message, {292, 475, 1018, 31}, 15, rose);
        else if (pending)
            label(g, "Press Enter to apply lyrics. Escape restores the saved line.", {292, 475, 1018, 31}, 15,
                  gold);
        else
        {
            int cursor = meter.cursor;
            int start = std::max(0, std::min(cursor - 9, score.size - 20));
            for (int j = start; j < std::min(score.size, start + 20); j++)
            {
                auto& note = score.event[j];
                R box(291.f + 40 * (j - start), 479, 36, 25);
                bool live = j == cursor;
                plate(g, box, live ? mint : raised, 5);
                label(g, String(helio::tract::phones[note.phone].code).toUpperCase(), box, 13,
                      live                                ? bg
                      : helio::tract::vocalic(note.phone) ? gold
                                                          : ink,
                      Justification::centred, true);
            }
            label(g,
                  String(score.syllables) + (score.syllables == 1 ? " syllable" : " syllables") + "   /   " +
                      String(score.size) + " sounds",
                  {1095, 476, 225, 32}, 14, dim, Justification::centredRight);
        }
        const char* tips[] = {"Shape the source and the resonant tract",
                              "Mod wheel adds vibrato   ·   Pressure increases effort",
                              "Imprint recalls a field recording’s spectrum",
                              "Borrow the gesture or add a second singer"};
        label(g, String::fromUTF8(tips[section]), {837, 547, 481, 33}, 14, dim, Justification::centredRight);
        if (section == 3)
        {
            label(g, "PARTNER", {295, 593, 203, 21}, 13, gold, Justification::centredLeft, true);
            label(g, "Duet starts on the next note", {295, 661, 224, 25}, 14, dim);
        }
    }
};
class Editor final : public AudioProcessorEditor
{
    Skin skin;
    Panel panel;
    TooltipWindow hints{this, 650};
    OpenGLContext gl;

  public:
    Editor(Instrument& p) : AudioProcessorEditor(p), panel(p)
    {
        setLookAndFeel(&skin);
        addAndMakeVisible(panel);
        setResizable(true, true);
        setResizeLimits(952, 595, 2448, 1530);
        if (auto* c = getConstrainer())
            c->setFixedAspectRatio(double(W) / H);
        setSize(1224, 765);
        if (SystemStats::getEnvironmentVariable("FAUNA_RENDERER", "") != "software")
        {
            gl.setContinuousRepainting(false);
            gl.attachTo(*this);
        }
    }
    void resized() override
    {
        float scale = std::min(float(getWidth()) / W, float(getHeight()) / H);
        panel.setTransform(AffineTransform::scale(scale).translated((getWidth() - W * scale) / 2,
                                                                    (getHeight() - H * scale) / 2));
    }
    void paint(G& g) override { g.fillAll(bg); }
    ~Editor() override
    {
        gl.detach();
        setLookAndFeel(nullptr);
    }
};
} // namespace ui
juce::AudioProcessorEditor* Instrument::createEditor()
{
    return new ui::Editor(*this);
}
} // namespace fauna
