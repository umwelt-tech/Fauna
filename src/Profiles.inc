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
    fade.addColour(.5, bg.withAlpha(.51f));
    g.setGradientFill(fade);
    g.fillRect(r);
}
struct Portrait final : Button
{
    int id = -1;
    Image photo;
    Portrait() : Button("Voice") { setMouseCursor(MouseCursor::PointingHandCursor); }
    void load(int next)
    {
        if (id == next)
            return;
        id = next;
        photo = loadPhoto(id);
        setTooltip("Choose a voice   /   " + credit(id));
        setTitle("Choose voice, " + animalName(id));
        repaint();
    }
    void paintButton(G& g, bool hot, bool) override
    {
        if (id < 0)
            return;
        R r = getLocalBounds().toFloat();
        animalPortrait(g, r, id, photo);
        bool large = r.getHeight() > 300;
        auto bottom = r.getBottom();
        if (large)
        {
            label(g, String(helio::fauna::animal(id).family).toUpperCase(), {21, bottom - 144, 290, 23}, 14,
                  mint, Justification::centredLeft, true);
            label(g, id == helio::fauna::human ? "Homo sapiens" : String::fromUTF8(photos[id].taxon),
                  {21, bottom - 70, 304, 22}, 16, ink);
            label(g, credit(id), {21, bottom - 35, 306, 18}, 13, dim);
        }
        label(g, animalName(id), {large ? 20.f : 10.f, bottom - (large ? 120 : 57), r.getWidth() - 52, 47},
              large ? 29 : 18, ink, Justification::centredLeft, true);
        const float x = r.getRight() - 28, y = bottom - (large ? 95 : 33);
        g.setColour(mint);
        g.drawLine(x - 6, y - 3, x, y + 3, 2);
        g.drawLine(x, y + 3, x + 6, y - 3, 2);
        if (hot)
            g.drawRoundedRectangle(r.reduced(1), 10, 2);
    }
};
struct Gallery final : Component, SettableTooltipClient
{
    int role = Species, selected = 0;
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
                setTooltip(credit(i));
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
        label(g, "Your words and settings stay in place.   /   Esc to go back", {524, 9, 848, 46}, 16, dim,
              Justification::centredRight);
        for (int i = 0; i < helio::fauna::count; ++i)
        {
            R r = tile(i);
            animalPortrait(g, r, i, thumbs[i]);
            label(g, animalName(i), r.removeFromBottom(34).reduced(9, 0), 16, ink, Justification::centredLeft,
                  true);
            if (selected == i)
            {
                g.setColour(mint);
                g.drawRoundedRectangle(tile(i).reduced(1), 10, 2);
            }
        }
    }
};
