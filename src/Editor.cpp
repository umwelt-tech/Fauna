#include "Plugin.h"
#include "DesktopAudio.h"
#include "RendererSupport.h"
#include <optional>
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
    gold{0xfff6be83}, ink{0xffeff7f2}, dim{0xff9cb3b7}, blue{0xff85c7ff}, rose{0xffff9981};
constexpr int W = 1440, H = 900;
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
    return String(v, p.step == 1 ? 0 : p.step >= .1f ? 1 : v < .1f ? 3 : 2) + String::fromUTF8(p.unit);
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
        setColour(Slider::textBoxBackgroundColourId, bg);
        setColour(Slider::textBoxOutlineColourId, edge);
        setColour(Slider::textBoxTextColourId, ink);
        setColour(Slider::backgroundColourId, edge);
        setColour(Slider::rotarySliderOutlineColourId, edge);
    }
    Font getComboBoxFont(ComboBox&) override { return font(15, true); }
    Font getPopupMenuFont() override { return font(15); }
    void drawButtonBackground(G& g, Button& b, const C&, bool hot, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced(.5f);
        C c = b.getToggleState() ? mint : hot ? edge : raised;
        if (b.getComponentID().startsWith("sort"))
            c = hot ? edge : bg;
        g.setColour(down ? c.darker(.2f) : c);
        g.fillRoundedRectangle(r, 6);
    }
    void drawButtonText(G& g, TextButton& b, bool, bool) override
    {
        bool header = b.getComponentID().startsWith("sort");
        auto r = b.getLocalBounds().toFloat();
        if (header)
            label(g, b.getButtonText(), r.reduced(13, 0), 15, dim, Justification::centredLeft, true);
        else
            label(g, b.getButtonText(), r, b.getButtonText().length() == 1 ? 25 : 15,
                  b.getToggleState() ? bg : ink, Justification::centred, true);
    }
};
#include "Profiles.inc"
#include "Browser.inc"
#include "Sculpt.inc"
#include "Performance.inc"
#include "Advanced.inc"
#include "About.inc"
#include "Settings.inc"
struct Panel final : Component, Timer
{
    Instrument& s;
    Portrait portrait;
    Sculpt sculpt;
    Timeline timeline;
    Envelope envelope;
    Advanced advanced;
    Browser browser;
    Gallery gallery;
    Logo logo{true};
    Settings settings;
    About about;
    TextEditor lyrics;
    TextButton load{"Open"}, save{"Save"}, back{String::fromUTF8("‹")}, next{String::fromUTF8("›")},
        preview{"Audition"}, stop{"Stop"}, apply{"Apply"};
    std::array<TextButton, 4> pages;
    std::array<TextButton, 4> scenes;
    MidiKeyboardComponent keyboard;
    std::unique_ptr<FileChooser> chooser;
    uint32_t version = 0;
    enum Page
    {
        Play,
        Browse,
        Edit,
        Preferences,
        Profiles,
        Info
    };
    Page page = Play, previous = Play, beforeInfo = Play, beforeSettings = Play;
    int program = -1;
    bool pending = false, modified = false;
    String message;
    Display meter;
    explicit Panel(Instrument& processor)
        : s(processor), sculpt(s), timeline(s), envelope(s), advanced(s), browser(s), settings(s), about(s),
          keyboard(s.keyboard, MidiKeyboardComponent::horizontalKeyboard)
    {
        setSize(W, H);
        auto add = [&](Component& c, int x, int y, int w, int h)
        {
            addAndMakeVisible(c);
            c.setBounds(x, y, w, h);
        };
        auto button = [&](Button& b, String id, int x, int y, int w, int h)
        {
            add(b, x, y, w, h);
            b.setComponentID(id);
            b.setWantsKeyboardFocus(false);
            b.setMouseCursor(MouseCursor::PointingHandCursor);
        };
        add(logo, 18, 10, 159, 60);
        add(settings, 24, 96, 1392, 668);
        add(about, 24, 96, 1392, 781);
        logo.onClick = settings.company.onClick = [this] { navigate(page == Info ? beforeInfo : Info); };
        about.close.onClick = [this] { navigate(beforeInfo); };
        settings.controlsChanged = [this] { configureControls(); };
        const char* titles[] = {"Instrument", "Presets", "Advanced", "Settings"};
        const char* ids[] = {"instrument", "browse", "advanced", "settings"};
        const int tabs[] = {185, 287, 374, 473, 561};
        for (int i = 0; i < int(pages.size()); ++i)
        {
            auto& b = pages[i];
            button(b, ids[i], tabs[i], 21, tabs[i + 1] - tabs[i] - 6, 39);
            b.setButtonText(titles[i]);
            b.onClick = [this, i] { navigate(Page(i)); };
        }
        button(back, "previous", 567, 21, 39, 39);
        button(next, "next", 952, 21, 39, 39);
        button(load, "open", 1017, 21, 70, 39);
        button(save, "save", 1093, 21, 70, 39);
        button(preview, "preview", 1181, 21, 100, 39);
        button(stop, "stop", 1287, 21, 67, 39);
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
        stop.setTooltip("Stop the audition and silence all voices.");
        load.onClick = [this] { file(false); };
        save.onClick = [this] { file(true); };
        add(portrait, 24, 96, 350, 386);
        portrait.setComponentID("chooseVoice");
        portrait.onClick = [this] { showGallery(Species); };
        add(sculpt, 390, 96, 1026, 386);
        sculpt.partner.onClick = [this] { showGallery(Partner); };
        const char* names[] = {"Anatomy", "Tissue", "Motion", "Duet"};
        for (int i = 0; i < 4; ++i)
        {
            auto& b = scenes[i];
            button(b, "scene" + String(i), 409 + i * 120, 109, 114, 33);
            b.setButtonText(names[i]);
            b.onClick = [this, i] { scene(i); };
        }
        add(timeline, 24, 497, 828, 267);
        timeline.preview = [this](int index, float progress)
        {
            if (index >= 0 && sculpt.scene != 0)
                scene(0);
            sculpt.scrub(timeline.score, index, progress);
        };
        add(envelope, 868, 497, 548, 267);
        add(advanced, 24, 184, 1392, 580);
        add(keyboard, 24, 781, 1392, 96);
        keyboard.setAvailableRange(36, 95);
        keyboard.setLowestVisibleKey(36);
        keyboard.setKeyWidth(1392.f / 35);
        keyboard.setScrollButtonsVisible(false);
        keyboard.setOctaveForMiddleC(4);
        keyboard.setColour(MidiKeyboardComponent::whiteNoteColourId, C(0xffe3ece6));
        keyboard.setColour(MidiKeyboardComponent::blackNoteColourId, bg);
        keyboard.setColour(MidiKeyboardComponent::keyDownOverlayColourId, mint);
        keyboard.setColour(MidiKeyboardComponent::mouseOverKeyOverlayColourId, mint.withAlpha(.38f));
        keyboard.setWantsKeyboardFocus(true);
        add(lyrics, 43, 541, 679, 40);
        lyrics.setComponentID("lyrics");
        lyrics.setFont(font(19));
        lyrics.setIndents(12, 8);
        lyrics.setInputRestrictions(240);
        lyrics.setTextToShowWhenEmpty("Type English words or / followed by phonemes", dim);
        lyrics.setTooltip(
            "Enter English or phonetics such as / m uw n. Press Enter or Apply, then play a key.");
        lyrics.onTextChange = [this]
        {
            pending = lyrics.getText() != s.readLine();
            apply.setToggleState(pending, dontSendNotification);
            message.clear();
            repaint();
        };
        lyrics.onReturnKey = [this] { submit(); };
        lyrics.onEscapeKey = [this] { resetText(); };
        button(apply, "apply", 733, 541, 99, 40);
        apply.onClick = [this] { submit(); };
        add(browser, 24, 96, 1392, 781);
        browser.onRecall = [this](int i, bool exit)
        {
            s.setCurrentProgram(i);
            sync();
            if (exit)
                navigate(previous);
        };
        browser.search.onEscapeKey = [this] { navigate(previous); };
        add(gallery, 24, 96, 1392, 781);
        gallery.setWantsKeyboardFocus(true);
        gallery.pick = [this](int id)
        {
            s.set(gallery.role, id);
            navigate(Play);
            sync();
        };
        scene(0);
        navigate(Play);
        sync();
        configureControls();
    }
    ~Panel() override
    {
        stopTimer();
        s.preview = false;
    }
    static constexpr std::string_view keyMap = "awsedftgyhujkolp;";
    void configureControls()
    {
        startTimerHz(Settings::rates[settings.rate]);
        keyboard.setVelocity(Settings::levels[settings.velocity], settings.velocity == 0);
        keyboard.clearKeyMappings();
        if (settings.octave)
        {
            keyboard.setKeyPressBaseOctave(settings.octave + 2);
            for (int i = 0; i < int(keyMap.size()); ++i)
                keyboard.setKeyPressForNote(KeyPress(keyMap[i], 0, 0), i);
        }
        if (keyboard.isShowing())
            keyboard.grabKeyboardFocus();
        repaint();
    }
    void scene(int n)
    {
        sculpt.choose(n);
        for (int i = 0; i < 4; ++i)
            scenes[i].setToggleState(i == n, dontSendNotification);
    }
    void showGallery(int id)
    {
        navigate(Profiles);
        gallery.show(id, int(s.get(id)));
        if (gallery.isShowing())
            gallery.grabKeyboardFocus();
    }
    void navigate(Page nextPage)
    {
        if (page == Play || page == Edit)
            previous = page;
        if (nextPage == Info && page != Info)
        {
            beforeInfo = page;
            about.openGL = settings.openGL;
            about.copy.setButtonText("Copy details");
            about.audio = audioInfo(s);
        }
        if (nextPage == Preferences && page != Preferences)
        {
            if (page != Info)
                beforeSettings = page;
            if (!settings.openGL)
                settings.checkDisplay();
            settings.audio = audioInfo(s);
            settings.updateButtons();
        }
        page = nextPage;
        for (int i = 0; i < int(pages.size()); ++i)
            pages[i].setToggleState(i == page, dontSendNotification);
        for (auto& b : scenes)
            b.setVisible(page == Play);
        portrait.setVisible(page == Play);
        sculpt.setVisible(page == Play);
        envelope.setVisible(page == Play);
        timeline.setVisible(page == Play);
        advanced.setVisible(page == Edit);
        browser.setVisible(page == Browse);
        gallery.setVisible(page == Profiles);
        settings.setVisible(page == Preferences);
        about.setVisible(page == Info);
        bool playing = page == Play || page == Edit;
        keyboard.setVisible(playing || page == Preferences);
        lyrics.setVisible(playing);
        apply.setVisible(playing);
        lyrics.setBounds(page == Edit ? 172 : 43, page == Edit ? 113 : 541, page == Edit ? 850 : 679, 40);
        apply.setBounds(page == Edit ? 1032 : 733, page == Edit ? 113 : 541, 99, 40);
        if (page == Browse && browser.search.isShowing())
            browser.search.grabKeyboardFocus();
        else if (keyboard.isShowing())
            keyboard.grabKeyboardFocus();
        else if (about.isShowing())
            about.close.grabKeyboardFocus();
        else if (gallery.isShowing())
            gallery.grabKeyboardFocus();
        repaint();
    }
    bool keyPressed(const KeyPress& key) override
    {
        if (key == KeyPress::escapeKey && page != Edit && page != Play)
        {
            navigate(page == Info ? beforeInfo : page == Preferences ? beforeSettings : previous);
            return true;
        }
        return false;
    }
    void mouseUp(const MouseEvent& e) override
    {
        if (R(613, 5, 333, 71).contains(e.position))
            navigate(page == Browse ? previous : Browse);
    }
    void step(int amount)
    {
        const auto& rows = browser.rows;
        if (rows.empty())
            return;
        auto it = std::find(rows.begin(), rows.end(), s.getCurrentProgram());
        int n = int(rows.size());
        int i = it == rows.end() ? (amount > 0 ? 0 : n - 1) : (int(it - rows.begin()) + amount + n) % n;
        s.setCurrentProgram(rows[i]);
        sync();
    }
    void submit()
    {
        message.clear();
        if (s.writeLine(lyrics.getText(), message))
        {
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
        auto line = s.readLine();
        lyrics.setText(line, false);
        std::string why;
        tract::compile(line.toStdString(), timeline.score, why);
        timeline.score.revision = version;
        timeline.inspect = -1;
        timeline.stop = timeline.first = 0;
        sculpt.scrubbed.reset();
        sculpt.first = timeline.score.motor.front();
        repaint();
    }
    void sync()
    {
        auto rev = s.revision.load();
        if (version != rev)
        {
            version = rev;
            program = s.getCurrentProgram();
            resetText();
            browser.selectCurrent();
        }
        auto patch = s.snapshot();
        const auto& loaded = library()[program];
        bool dirty = lyrics.getText() != String(loaded.words);
        for (int i = 0; i < N; ++i)
            dirty |= std::abs(patch[i] - loaded.p[i]) > dials[i].step * .501f + .00001f;
        if (dirty != modified)
        {
            modified = dirty;
            repaint(609, 6, 342, 65);
        }
        portrait.load(int(patch[Species]));
        preview.setToggleState(s.preview.load(), dontSendNotification);
        preview.setButtonText(s.preview ? "Playing" : "Audition");
        meter = s.display();
        sculpt.update(meter, patch);
        timeline.update(meter, patch);
        envelope.update(meter, patch);
        repaint(1364, 6, 56, 64);
    }
    void timerCallback() override
    {
        sync();
        if (page == Preferences || page == Info)
        {
            auto& value = page == Preferences ? settings.audio : about.audio;
            if (auto nextAudio = audioInfo(s); nextAudio != value)
            {
                value = nextAudio;
                repaint();
            }
        }
    }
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
        g.fillRect(0, 0, W, 80);
        g.setColour(edge);
        g.drawHorizontalLine(80, 0, W);
        if (program >= 0)
        {
            const auto& a = library()[program];
            label(g,
                  String(banks[a.collection]).toUpperCase() + "   /   " +
                      String(program + 1).paddedLeft('0', 3) + (modified ? "   /   EDITED" : ""),
                  {621, 10, 316, 22}, 13, gold, Justification::centred, true);
            label(g, a.name, {621, 30, 316, 35}, 22, ink, Justification::centred, true);
        }
        float amount = std::sqrt(std::max(0.f, s.peak.load()));
        for (int j = 0; j < 8; ++j)
        {
            g.setColour(j < amount * 8 ? (j > 5 ? gold : mint) : edge.brighter(.13f));
            g.fillRoundedRectangle(1372 + j * 5, 24, 3, 12, 1);
        }
        label(g, String(meter.active) + "/16", {1368, 36, 47, 22}, 13, dim, Justification::centred);
        if (page == Edit)
        {
            plate(g, {24, 96, 1392, 74});
            label(g, "Motor score", {43, 111, 125, 43}, 18, ink, Justification::centredLeft, true);
            label(g, "Words or / phonemes", {1148, 111, 247, 43}, 16, dim, Justification::centredRight);
        }
    }
    void paintOverChildren(G& g) override
    {
        if (page == Preferences && settings.octave)
        {
            for (int i = 0; i < int(keyMap.size()); ++i)
            {
                int note = 12 * (settings.octave + 2) + i;
                auto key = keyboard.getRectangleForKey(note).translated(keyboard.getX(), keyboard.getY());
                bool black = MidiMessage::isMidiNoteBlack(note);
                auto box =
                    R(0, 0, 20, 19).withCentre({key.getCentreX(), key.getBottom() - (black ? 15.f : 24.f)});
                g.setColour(black ? raised : bg);
                g.fillRoundedRectangle(box, 4);
                label(g, String::charToString(keyMap[i]).toUpperCase(), box, 14, mint, Justification::centred,
                      true);
            }
        }
        if (message.isNotEmpty() && page != Preferences && page != Info)
        {
            R r(280, 694, 880, 52);
            plate(g, r, C(0xff452728));
            label(g, message, r.reduced(15, 0), 17, rose, Justification::centred, true);
        }
        else if (page == Play)
            label(g, pending ? "Enter to apply   /   Esc to undo" : "Words or / phonemes",
                  {189, 507, 285, 30}, 15, pending ? gold : dim);
    }
};
class Editor final : public AudioProcessorEditor, private OpenGLRenderer, private Timer
{
    Skin skin;
    Panel panel;
    TooltipWindow hints{this, 650};
    std::atomic<bool> rendered{false};
    double waitingSince = 0;
    OpenGLContext gl;

    // JUCE can recreate the context when a host hides or reparents the editor.
    // GL callbacks only report progress. Detach on the message thread.
    void newOpenGLContextCreated() override { rendered = false; }
    void renderOpenGL() override { rendered = true; }
    void openGLContextClosing() override { rendered = false; }
    void timerCallback() override
    {
        if (rendered || !isShowing() || getLocalBounds().isEmpty() || gl.getTargetComponent() != this)
        {
            waitingSince = 0;
            return;
        }

        const auto now = Time::getMillisecondCounterHiRes();
        if (waitingSince == 0)
            waitingSince = now;
        else if (now - waitingSince >= 4000)
        {
            // A failed display or host should not change the saved preference.
            panel.settings.glFailed = true;
            panel.settings.switchRenderer(false);
        }
    }

  public:
    Editor(Instrument& p) : AudioProcessorEditor(p), panel(p)
    {
        setLookAndFeel(&skin);
        addAndMakeVisible(panel);
        setResizable(true, true);
        float initialScale = .9f;
        if (p.wrapperType == AudioProcessor::wrapperType_Standalone)
        {
            // A tiling window manager owns the outer size. Constraining the
            // editor there makes the JUCE window repeatedly request a resize.
            // Fit the artwork inside the space we actually get in resized().
            if (const auto* display = Desktop::getInstance().getDisplays().getPrimaryDisplay())
            {
                const auto area = display->userBounds;
                initialScale =
                    std::min({initialScale, area.getWidth() * .96f / W, area.getHeight() * .90f / H});
            }
        }
        else
        {
            setResizeLimits(1008, 630, 3840, 2400);
            if (auto* c = getConstrainer())
                c->setFixedAspectRatio(double(W) / H);
        }
        setSize(roundToInt(W * initialScale), roundToInt(H * initialScale));

        gl.setRenderer(this);
        gl.setContinuousRepainting(false);
        panel.settings.render = [this](bool useGL)
        {
            waitingSince = 0;
            if (useGL)
            {
                rendered = false;
                gl.attachTo(*this);
                startTimer(250);
            }
            else
            {
                stopTimer();
                gl.detach();
            }
            panel.about.openGL = useGL;
            repaint();
        };
        if (panel.settings.openGL)
            panel.settings.render(true);
    }
    void resized() override
    {
        float scale = std::min(float(getWidth()) / W, float(getHeight()) / H);
        if (scale <= 0)
            return;
        panel.setTransform(AffineTransform::scale(scale).translated((getWidth() - W * scale) / 2,
                                                                    (getHeight() - H * scale) / 2));
    }
    void paint(G& g) override { g.fillAll(bg); }
    ~Editor() override
    {
        stopTimer();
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
