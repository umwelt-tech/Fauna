// The index into the factory bank is stable across searches and sort orders.
struct Browser final : Component, ListBoxModel
{
    Instrument& s;
    TextEditor search;
    TextButton clear{"Clear filters"};
    std::array<TextButton, 3> collection;
    std::vector<std::unique_ptr<TextButton>> tags;
    enum Column
    {
        Number,
        Name,
        Family,
        Voice,
        Collection,
        Tags,
        columns
    };
    static constexpr int boundaries[] = {12, 86, 349, 520, 797, 998, 1376};
    static constexpr const char* headings[] = {"#", "Instrument", "Family", "Animal", "Collection", "Tags"};
    std::array<TextButton, columns> headers;
    ListBox list{"Factory presets", this};
    std::vector<int> rows;
    int group = 0, column = Number;
    bool ascending = true, following = false;
    std::function<void(int, bool)> onRecall;

    explicit Browser(Instrument& processor) : s(processor)
    {
        setComponentID("browser");
        addAndMakeVisible(search);
        search.setComponentID("search");
        search.setColour(TextEditor::textColourId, ink);
        search.setFont(font(18));
        search.setIndents(42, 10);
        search.setBounds(16, 76, 598, 43);
        search.setTitle("Search presets");
        search.onTextChange = [this] { filter(); };
        search.onReturnKey = [this]
        {
            filter();
            if (!rows.empty())
                onRecall(rows.front(), true);
        };
        addAndMakeVisible(clear);
        clear.setComponentID("clear");
        clear.setBounds(1241, 76, 135, 43);
        clear.onClick = [this]
        {
            search.setText("", false);
            group = 0;
            for (auto& b : tags)
                b->setToggleState(false, dontSendNotification);
            filter();
        };
        for (int i = 0; i < 3; ++i)
        {
            auto& b = collection[i];
            addAndMakeVisible(b);
            b.setBounds(637 + i * 165, 76, 159, 43);
            b.setButtonText(i ? banks[i - 1] : "All collections");
            b.setComponentID("collection" + String(i));
            b.onClick = [this, i]
            {
                group = i;
                filter();
            };
        }
        StringArray words;
        for (const auto& patch : library())
            words.addArray(tokens(patch.tags));
        words.removeDuplicates(false);
        words.sort(true);
        int i = 0;
        for (const auto& word : words)
        {
            auto& b = *tags.emplace_back(std::make_unique<TextButton>(word));
            addAndMakeVisible(b);
            b.setComponentID("tag" + word);
            int span = 1366 / words.size();
            b.setBounds(16 + span * i++, 137, span - 6, 34);
            b.setClickingTogglesState(true);
            b.onClick = [this] { filter(); };
        }
        for (int j = 0; j < columns; ++j)
        {
            auto& b = headers[j];
            addAndMakeVisible(b);
            b.setComponentID("sort" + String(j));
            b.setBounds(boundaries[j], 191, boundaries[j + 1] - boundaries[j] - 2, 37);
            b.onClick = [this, j]
            {
                ascending = column != j || !ascending;
                column = j;
                filter();
            };
        }
        addAndMakeVisible(list);
        list.setComponentID("presets");
        list.setRowHeight(48);
        list.setBounds(0, 231, 1392, 432);
        list.setColour(ListBox::backgroundColourId, surface);
        list.getViewport()->setScrollBarThickness(9);
        filter();
    }
    ~Browser() override { list.setModel(nullptr); }
    static StringArray tokens(const String& text) { return StringArray::fromTokens(text, " ", ""); }
    static String field(int i, int c)
    {
        const auto& a = library()[i];
        switch (c)
        {
        case Name:
            return a.name;
        case Family:
            return a.family;
        case Voice:
            return animalName(a.p[Species]);
        case Collection:
            return banks[a.collection];
        case Tags:
            return a.tags;
        default:
            return String(i + 1).paddedLeft('0', 3);
        }
    }
    void filter()
    {
        for (int i = 0; i < 3; ++i)
            collection[i].setToggleState(i == group, dontSendNotification);
        for (int j = 0; j < columns; ++j)
            headers[j].setButtonText(String(headings[j]) +
                                     (column == j ? String::fromUTF8(ascending ? "   ↑" : "   ↓") : ""));
        following = true;
        const auto terms = tokens(search.getText().trim());
        rows.clear();
        for (int i = 0; i < total; ++i)
        {
            const auto& patch = library()[i];
            if (group && patch.collection + 1 != group)
                continue;
            auto tagList = tokens(patch.tags);
            if (std::any_of(tags.begin(), tags.end(), [&](const auto& b)
                            { return b->getToggleState() && !tagList.contains(b->getButtonText()); }))
                continue;
            String text = patch.description + " " + patch.words + " " +
                          helio::fauna::animal(int(patch.p[Species])).family;
            for (int node = 0; node < 6; ++node)
                if (patch.p[module(node)] > 0)
                    text += " " + String(partName(patch.p, node));
            if (patch.p[Duet] > 0 || patch.p[Blend] > 0)
                text += " " + animalName(patch.p[Partner]);
            for (int c = Name; c < columns; ++c)
                text += " " + field(i, c);
            if (std::all_of(terms.begin(), terms.end(),
                            [&](const auto& term)
                            {
                                return term.containsOnly("0123456789") ? term.getIntValue() == i + 1
                                                                       : text.containsIgnoreCase(term);
                            }))
                rows.push_back(i);
        }
        std::stable_sort(rows.begin(), rows.end(),
                         [&](int a, int b)
                         {
                             int cmp = field(a, column).compareNatural(field(b, column));
                             return ascending ? cmp < 0 : cmp > 0;
                         });
        list.updateContent();
        list.setVisible(!rows.empty());
        list.setVerticalPosition(0);
        selectCurrent();
    }
    void selectCurrent()
    {
        following = true;
        auto it = std::find(rows.begin(), rows.end(), s.getCurrentProgram());
        if (it == rows.end())
            list.deselectAllRows();
        else
        {
            int n = int(it - rows.begin());
            list.selectRow(n);
            list.scrollToEnsureRowIsOnscreen(n);
        }
        following = false;
        repaint();
    }
    int getNumRows() override { return int(rows.size()); }
    void selectedRowsChanged(int row) override
    {
        if (!following && isPositiveAndBelow(row, getNumRows()) && rows[row] != s.getCurrentProgram())
            onRecall(rows[row], false);
    }
    void listBoxItemDoubleClicked(int row, const MouseEvent&) override { returnKeyPressed(row); }
    void returnKeyPressed(int row) override
    {
        if (isPositiveAndBelow(row, getNumRows()))
            onRecall(rows[row], true);
    }
    void paintListBoxItem(int row, G& g, int, int h, bool selected) override
    {
        if (!isPositiveAndBelow(row, getNumRows()))
            return;
        if (selected)
        {
            g.fillAll(C(0xffd7dcc1));
            g.setColour(mint);
            g.fillRect(0, 0, 4, h);
        }
        else if (row % 2 == 1)
            g.fillAll(C(0xfff2e4c8));
        int i = rows[row];
        for (int col = 0; col < Tags; ++col)
        {
            R r(float(boundaries[col] + 13), 0, float(boundaries[col + 1] - boundaries[col] - 25), float(h));
            label(g, field(i, col), r, col == Name ? 18 : 16,
                  selected      ? mint
                  : col == Name ? ink
                                : dim,
                  Justification::centredLeft, col == Name);
        }
        float x = boundaries[Tags] + 10;
        for (auto word : tokens(field(i, Tags)))
        {
            float w = GlyphArrangement::getStringWidth(font(14), word) + 19;
            g.setColour((selected ? mint : dim).withAlpha(.10f));
            g.fillRoundedRectangle(x, 12, w, 24, 5);
            label(g, word, {x, 12, w, 24}, 14, selected ? ink : dim, Justification::centred);
            x += w + 6;
        }
    }
    void paintOverChildren(G& g) override
    {
        g.setColour(dim);
        g.drawEllipse(30, 89, 13, 13, 1.7f);
        g.drawLine(41, 100, 47, 106, 1.7f);
        if (search.isEmpty())
            label(g, "Search instruments, animals, tags or words", {61, 76, 532, 43}, 17, dim);
    }
    void paint(G& g) override
    {
        plate(g, getLocalBounds().toFloat());
        label(g, "Preset browser", {17, 10, 320, 50}, 30, ink, Justification::centredLeft, true);
        label(g, String(getNumRows()) + " of " + String(total) + " instruments", {325, 16, 310, 43}, 17,
              mint);
        label(g, "Select a row to load it. Double-click or press Esc to go back.", {650, 16, 724, 43}, 16,
              dim, Justification::centredRight);
        if (rows.empty())
            label(g, "No matching instruments. Try fewer tags or clear the filters.", {12, 365, 1365, 50}, 20,
                  dim, Justification::centred);
        g.setColour(edge);
        g.drawHorizontalLine(676, 16, 1375);
        int i = s.getCurrentProgram();
        const auto& a = library()[i];
        label(g, "LOADED   /   " + field(i, Number), {20, 688, 173, 24}, 14, mint, Justification::centredLeft,
              true);
        label(g, a.name, {20, 712, 338, 42}, 23, ink, Justification::centredLeft, true);
        String source = animalName(a.p[Species]);
        if (a.p[Duet] > 0)
            source += "   +   " + animalName(a.p[Partner]);
        label(g, source, {366, 688, 990, 26}, 16, gold, Justification::centredLeft, true);
        label(g, a.description, {366, 714, 990, 38}, 17, ink);
    }
};
