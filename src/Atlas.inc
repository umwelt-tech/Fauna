// Shared printing and typography for the atlas. Keep the paper deterministic
// and separate from the simulation's turbulence and variation generators.
const C bg{0xfffaefd8}, surface{0xfff8edd5}, edge{0xffb9a37e}, raised{0xffeddfbd}, mint{0xff135a50},
    gold{0xff995011}, ink{0xff292018}, dim{0xff675043}, blue{0xff26587a}, rose{0xff9e3415};
constexpr int W = 1440, H = 900;
constexpr float pi = MathConstants<float>::pi;
Font font(float size, bool bold = false, bool italic = false)
{
    static const auto roman =
        Typeface::createSystemTypefaceFor(AtlasData::XCharterRoman_otf, AtlasData::XCharterRoman_otfSize);
    static const auto heavy =
        Typeface::createSystemTypefaceFor(AtlasData::XCharterBold_otf, AtlasData::XCharterBold_otfSize);
    static const auto slanted =
        Typeface::createSystemTypefaceFor(AtlasData::XCharterItalic_otf, AtlasData::XCharterItalic_otfSize);
    return Font(FontOptions(italic ? slanted : bold ? heavy : roman).withHeight(size * 1.1f));
}
void label(G& g, const String& s, R r, float size, C c, int align = Justification::centredLeft,
           bool bold = false, bool italic = false)
{
    g.setColour(c);
    g.setFont(font(size, bold, italic));
    g.drawText(s, r, Justification(align), true);
}
void registration(G& g, float x, float y, float radius = 5)
{
    g.setColour(rose.withAlpha(.8f));
    g.drawLine(x - radius, y, x + radius, y, 1);
    g.drawLine(x, y - radius, x, y + radius, 1);
}
void plate(G& g, R r, C fill = surface, float = 0)
{
    g.setColour(fill.withAlpha(.57f));
    g.fillRect(r);
    g.setColour(edge);
    g.drawRect(r.reduced(.5f), 1);
}

Image paperTexture()
{
    Image paper(Image::RGB, 256, 256, false);
    Image::BitmapData data(paper, Image::BitmapData::writeOnly);
    Random random(1971);
    for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x)
        {
            int d = random.nextInt(11) - 5;
            if (random.nextInt(115) == 0)
                d -= random.nextInt(29);
            data.setPixelColour(x, y, C(uint8(249 + d), uint8(237 + d), uint8(212 + d)));
        }
    return paper;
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
        setColour(ComboBox::backgroundColourId, bg);
        setColour(ComboBox::textColourId, ink);
        setColour(ComboBox::outlineColourId, edge);
        setColour(ComboBox::arrowColourId, mint);
        setColour(PopupMenu::backgroundColourId, surface);
        setColour(PopupMenu::textColourId, ink);
        setColour(PopupMenu::highlightedBackgroundColourId, mint);
        setColour(PopupMenu::highlightedTextColourId, bg);
        setColour(TextEditor::backgroundColourId, C(0xfffff6df));
        setColour(TextEditor::textColourId, ink);
        setColour(TextEditor::outlineColourId, dim);
        setColour(TextEditor::focusedOutlineColourId, rose);
        setColour(TextEditor::highlightColourId, mint);
        setColour(TextEditor::highlightedTextColourId, bg);
        setColour(ScrollBar::thumbColourId, dim);
        setColour(CaretComponent::caretColourId, rose);
        setColour(TooltipWindow::backgroundColourId, raised);
        setColour(TooltipWindow::textColourId, ink);
        setColour(TooltipWindow::outlineColourId, edge);
        setColour(Slider::textBoxBackgroundColourId, bg);
        setColour(Slider::textBoxOutlineColourId, edge);
        setColour(Slider::textBoxTextColourId, ink);
        setColour(Slider::backgroundColourId, edge);
        setColour(Slider::rotarySliderOutlineColourId, edge);
    }
    Font getComboBoxFont(ComboBox&) override { return font(15, true); }
    Font getPopupMenuFont() override { return font(15); }
    Font getLabelFont(Label&) override { return font(15); }
    static bool isTab(const String& id)
    {
        return id == "buildBody" || id == "wordsPage" || id == "instrument" || id == "browse" ||
               id == "advanced" || id == "settings" || id.startsWith("scene");
    }
    void drawButtonBackground(G& g, Button& b, const C&, bool hot, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced(.5f);
        const auto& id = b.getComponentID();
        if (isTab(id))
        {
            if (hot || down)
            {
                g.setColour(raised);
                g.fillRect(r);
            }
            if (b.getToggleState())
            {
                g.setColour(rose);
                g.fillRect(r.reduced(3, 0).removeFromBottom(3.5f));
            }
            return;
        }
        if (id == "next" || id == "previous")
            return;
        bool primary = b.getToggleState() || id == "apply";
        g.setColour(primary ? (hot ? mint.brighter(.16f) : mint) : hot || down ? raised : bg.withAlpha(.44f));
        g.fillRect(r);
        g.setColour(primary ? mint : ink.withAlpha(.64f));
        g.drawRect(r, 1.f);
        if (b.hasKeyboardFocus(false))
        {
            g.setColour(rose);
            g.drawRect(r.reduced(2), 1.f);
        }
    }
    void drawButtonText(G& g, TextButton& b, bool hot, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        const auto& id = b.getComponentID();
        if (id == "next" || id == "previous" || id == "preview" || id == "stop")
        {
            if (id == "next" || id == "previous")
            {
                g.setColour(hot ? rose : ink);
                Path arrow;
                const float d = id == "next" ? 6.f : -6.f;
                arrow.addTriangle(19 - d, 11, 19 - d, 28, 19 + d, 19.5f);
                g.fillPath(arrow);
                return;
            }
            g.setColour(b.getToggleState() ? bg : ink);
            if (id == "stop")
                g.fillRect(8, 15, 9, 9);
            else
            {
                Path arrow;
                arrow.addTriangle(10, 13, 10, 26, 20, 19.5f);
                g.fillPath(arrow);
            }
            r.removeFromLeft(13);
        }
        if (isTab(id))
            label(g, b.getButtonText(), r, id.startsWith("scene") ? 16 : 17, b.getToggleState() ? rose : ink,
                  Justification::centred, false, true);
        else if (id.startsWith("sort"))
            label(g, b.getButtonText(), r.reduced(13, 0), 15, ink, Justification::centredLeft, true);
        else
            label(g, b.getButtonText(), r, 15, b.getToggleState() || id == "apply" ? bg : ink,
                  Justification::centred, false, true);
    }
};
