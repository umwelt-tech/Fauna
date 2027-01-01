struct Photo
{
    int start, bytes, id, record, focus;
    const char *credit, *taxon, *license;
};
constexpr Photo photos[] = {
#include "../sound/Wildlife.inc"
};
static_assert(std::size(photos) == helio::fauna::human);
String animalName(int id)
{
    return helio::fauna::animal(id).name;
}
String credit(int id)
{
    if (id == helio::fauna::human)
        return "Homo sapiens";
    return String::fromUTF8(photos[id].credit) + "   /   " + photos[id].license;
}
Image loadPhoto(int id)
{
    if (id == helio::fauna::human)
        return {};
    auto& p = photos[id];
    return ImageFileFormat::loadFrom(AnatomyData::Wildlife_bin + p.start, p.bytes);
}
void animalPortrait(G& g, R r, int id, const Image& image)
{
    Graphics::ScopedSaveState restore(g);
    Path clip;
    clip.addRoundedRectangle(r, 11);
    g.reduceClipRegion(clip);
    g.setColour(raised);
    g.fillRect(r);
    if (image.isValid())
    {
        float scale = std::max(r.getWidth() / image.getWidth(), r.getHeight() / image.getHeight());
        g.drawImageTransformed(
            image, AffineTransform::scale(scale).translated(
                       r.getCentreX() - image.getWidth() * scale * .5f,
                       r.getY() + (r.getHeight() - image.getHeight() * scale) * photos[id].focus * .01f));
    }
    else
    {
        Path face;
        face.startNewSubPath(42, 202);
        face.cubicTo(102, 146, 11, 74, 101, 31);
        face.cubicTo(174, -2, 227, 47, 215, 84);
        face.lineTo(237, 115);
        face.lineTo(217, 121);
        face.lineTo(218, 131);
        face.lineTo(204, 136);
        face.lineTo(215, 141);
        face.lineTo(209, 148);
        face.quadraticTo(215, 172, 183, 166);
        face.quadraticTo(163, 166, 159, 211);
        face.scaleToFit(r.getX() + r.getWidth() * .26f, r.getY() + 4, r.getWidth() * .6f,
                        r.getHeight() * .78f, true);
        for (int i = 0; i < 16; ++i)
        {
            g.setColour(mint.withAlpha(.8f - .046f * i));
            g.strokePath(face, PathStrokeType(1.5f),
                         AffineTransform::translation(-i * r.getWidth() * .016f, i * .9f));
        }
    }
    ColourGradient fade(bg.withAlpha(0.f), 0, r.getY() + r.getHeight() * .21f, bg, 0, r.getBottom(), false);
    fade.addColour(.5, bg.withAlpha(.55f));
    g.setGradientFill(fade);
    g.fillRect(r);
}
// The five source plates stay intact. Decode the requested plate once for
// all editors, then select a square with the same optics as the field guide.
struct Illustrations
{
    std::array<Image, 5> sheets;
    Image cell(int id)
    {
        const int sheet = id < 24 ? id / 8 + 1 : id < 32 ? 0 : 4;
        const int index = id < 32 ? id % 8 : id - 32;
        auto& page = sheets[sheet];
        if (!page.isValid())
        {
            int bytes = 0;
            const auto* data =
                AtlasData::getNamedResource(("Plate" + String(sheet) + "_png").toRawUTF8(), bytes);
            page = ImageFileFormat::loadFrom(data, bytes);
            if (!page.isValid())
                return {};
            // Let the light parts of the print take on the colour of the page.
            Image::BitmapData pixels(page, Image::BitmapData::readWrite);
            for (int y = 0; y < pixels.height; ++y)
                for (int x = 0; x < pixels.width; ++x)
                {
                    const auto c = pixels.getPixelColour(x, y);
                    if (c.getAlpha() < 34)
                        pixels.setPixelColour(x, y, Colours::transparentBlack);
                    else if (const int light = std::min({c.getRed(), c.getGreen(), c.getBlue()}); light > 218)
                        pixels.setPixelColour(x, y, c.withMultipliedAlpha((255 - light) / 37.f));
                }
        }
        const int columns = sheet == 4 ? 3 : 4;
        const int side = page.getWidth() / columns;
        return page.getClippedImage(
            {index % columns * page.getWidth() / columns, index / columns * side, side, side});
    }
};
struct Portrait final : Button
{
    SharedResourcePointer<Illustrations> atlas;
    int id = -1;
    Image print;
    Portrait() : Button("Voice") { setMouseCursor(MouseCursor::PointingHandCursor); }
    void load(int next)
    {
        if (id == next)
            return;
        id = next;
        print = atlas->cell(id);
        setTooltip("Choose a voice or view field photographs");
        setTitle("Choose voice, " + animalName(id));
        repaint();
    }
    void paintButton(G& g, bool hot, bool) override
    {
        if (id < 0)
            return;
        R r = getLocalBounds().toFloat();
        bool large = r.getHeight() > 300;
        if (large)
        {
            label(g, "Voice", {10, 3, 115, 22}, 17, dim, Justification::centredLeft, false, true);
            label(g, "Fig. " + String(id + 1), {204, 3, 133, 22}, 16, dim, Justification::centredRight, false,
                  true);
            label(g, animalName(id), {10, 24, 317, 39}, animalName(id).length() > 18 ? 21 : 27,
                  hot ? rose : ink, Justification::centredLeft, true);
            Path arrow;
            arrow.addTriangle(319, 43, 332, 43, 325.5f, 50);
            g.setColour(hot ? rose : ink);
            g.fillPath(arrow);
            g.drawHorizontalLine(65, 10, 336);
            if (print.isValid())
                g.drawImage(print, {0, 68, r.getWidth(), 286}, RectanglePlacement::centred);
            label(g, id == helio::fauna::human ? "Homo sapiens" : String::fromUTF8(photos[id].taxon),
                  {9, 352, 332, 32}, 17, dim, Justification::centred, false, true);
        }
        else
        {
            if (print.isValid())
                g.drawImage(print, r.withTrimmedBottom(30), RectanglePlacement::centred);
            label(g, animalName(id), r.removeFromBottom(30), 17, ink, Justification::centred, true);
        }
        if (hot)
        {
            g.setColour(rose);
            g.drawRect(getLocalBounds(), 1);
        }
    }
};
struct Gallery final : Component, SettableTooltipClient
{
    int role = Species, selected = 0;
    SharedResourcePointer<Illustrations> atlas;
    TextButton mode{"Field photographs"};
    Gallery()
    {
        addAndMakeVisible(mode);
        mode.setBounds(457, 14, 187, 37);
        mode.setComponentID("fieldPhotos");
        mode.setClickingTogglesState(true);
        mode.onClick = [this]
        {
            mode.setButtonText(mode.getToggleState() ? "Illustrations" : "Field photographs");
            repaint();
        };
    }
    std::array<Image, helio::fauna::count> thumbs;
    std::function<void(int)> pick;
    void show(int id, int current)
    {
        role = id;
        selected = current;
        for (int i = 0; i < helio::fauna::human; ++i)
            if (thumbs[i].isNull())
            {
                auto photo = loadPhoto(i);
                const float scale = 340.f / std::max(1, photo.getWidth());
                thumbs[i] = photo.rescaled(340, roundToInt(photo.getHeight() * scale));
            }
        setVisible(true);
        repaint();
    }
    static R tile(int i) { return {14.f + 195 * (i % 7), 65.f + 118 * (i / 7), 188, 111}; }
    void mouseUp(const MouseEvent& e) override
    {
        for (int i = 0; i < helio::fauna::count; ++i)
            if (tile(i).contains(e.position))
            {
                pick(i);
                return;
            }
    }
    void mouseMove(const MouseEvent& e) override
    {
        for (int i = 0; i < helio::fauna::count; ++i)
            if (tile(i).contains(e.position))
            {
                setTooltip(mode.getToggleState() ? credit(i) : animalName(i));
                setMouseCursor(MouseCursor::PointingHandCursor);
                return;
            }
        setTooltip({});
        setMouseCursor(MouseCursor::NormalCursor);
    }
    void paint(G& g) override
    {
        plate(g, getLocalBounds().toFloat());
        label(g, role == Species ? "Choose a voice" : "Choose a partner", {15, 9, 450, 46}, 27, ink,
              Justification::centredLeft, true);
        label(g,
              role == Species ? "Fits the selected anatomy and keeps your words.   /   Esc to go back"
                              : "Your words and settings stay in place.   /   Esc to go back",
              {660, 9, 712, 46}, 16, dim, Justification::centredRight);
        for (int i = 0; i < helio::fauna::count; ++i)
        {
            R r = tile(i);
            if (mode.getToggleState())
                animalPortrait(g, r, i, thumbs[i]);
            else
            {
                g.drawImage(atlas->cell(i), r.withTrimmedBottom(29).reduced(1), RectanglePlacement::centred);
                g.setColour(edge);
                g.drawRect(r, .65f);
            }
            label(g, animalName(i), r.removeFromBottom(34).reduced(6, 0),
                  animalName(i).length() > 18 ? 13 : 15, ink, Justification::centred, true);
            if (selected == i)
            {
                g.setColour(mint);
                g.drawRect(tile(i).reduced(1), 2);
            }
        }
    }
};
