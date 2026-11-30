#include "PluginEditor.h"
#include "Presets.h"

static constexpr int kW = 1100, kH = 880, kCell = 80, kRow0 = 484, kRowH = 128, kSecH = 122, kAvail = 1040;

static juce::String upperEs(const juce::String& s) {
    return s.toUpperCase().replace(juce::String::fromUTF8("\xc3\xb3"), juce::String::fromUTF8("\xc3\x93")).replace(juce::String::fromUTF8("\xc3\xa9"), juce::String::fromUTF8("\xc3\x89"))
            .replace(juce::String::fromUTF8("\xc3\xa1"), juce::String::fromUTF8("\xc3\x81")).replace(juce::String::fromUTF8("\xc3\xad"), juce::String::fromUTF8("\xc3\x8d"));
}

static bool rvIsVocalId(const std::string& n) {
#define X(id,nm,mn,mx,df,sk,sec) if (sec <= 6 && n == #id) return true;
    RV_PARAMS(X)
#undef X
    return false;
}

RVEditor::RVEditor(RVProcessor& p) : AudioProcessorEditor(&p), proc(p) {
    theme = juce::jlimit(0, 2, (int)proc.apvts.state.getProperty("theme", 1));
    hmode = juce::jlimit(0, 3, (int)proc.apvts.state.getProperty("hmode", 0));
    season = juce::jlimit(0, 3, (int)proc.apvts.state.getProperty("season", rvPresetSeason(proc.getCurrentProgram())));
    lastProg = proc.getCurrentProgram();
    loadImages();
    look.setTheme(theme);
    setLookAndFeel(&look);
    addAndMakeVisible(content);
    content.addAndMakeVisible(scene);
    content.addAndMakeVisible(panels);
    panels.setInterceptsMouseClicks(false, false);
    panels.fn = [this](juce::Graphics& g) { paintPanels(g); };
    content.addAndMakeVisible(brand);
    brand.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    brand.fn = [this](juce::Graphics& g) { paintBrand(g); };
    brand.down = [this](const juce::MouseEvent&) { openCredits(true); };
    content.addAndMakeVisible(meter);
    meter.setInterceptsMouseClicks(false, false);
    meter.fn = [this](juce::Graphics& g) { paintMeter(g); };

    // presets agrupados
    const struct { const char* name; int a, b; } groups[] = { { "Voz", 0, 4 }, { "Master (version 1)", 5, 13 }, { "Voz + Master", 14, 14 }, { "Master nuevos", 15, 19 } };
    for (auto& gr : groups) {
        presetBox.addSectionHeading(gr.name);
        for (int i = gr.a; i <= gr.b && i < proc.getNumPrograms(); ++i) presetBox.addItem(proc.getProgramName(i), i + 1);
    }
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx < 0) return;
        lastProg = idx;
        proc.setCurrentProgram(idx);
        season = rvPresetSeason(idx); hmode = 0;
        seBox.setSelectedId(season + 1, juce::dontSendNotification); hmBox.setSelectedId(hmode + 1, juce::dontSendNotification);
        bool hasV = false;
        for (auto& kv : rvPresets()[(size_t)idx].v) if (rvIsVocalId(kv.first)) hasV = true;
        showTab(hasV || idx == 0 ? 0 : 1);
        syncSimple();
        applyScene();
    };
    content.addAndMakeVisible(presetBox);
    for (auto* b : { &vocalBtn, &masterBtn }) { b->setClickingTogglesState(true); content.addAndMakeVisible(b); }
    vocalAtt = std::make_unique<BA>(proc.apvts, "vocalOn", vocalBtn);
    masterAtt = std::make_unique<BA>(proc.apvts, "masterOn", masterBtn);
    for (auto* b : { &modeSimple, &modeAdv }) { b->setClickingTogglesState(true); b->setRadioGroupId(79); content.addAndMakeVisible(b); }
    modeSimple.onClick = [this] { applyMode(false); }; modeAdv.onClick = [this] { applyMode(true); };
    for (auto* b : { &tabVoz, &tabMaster }) { b->setClickingTogglesState(true); b->setRadioGroupId(77); content.addAndMakeVisible(b); }
    tabVoz.onClick = [this] { showTab(0); }; tabMaster.onClick = [this] { showTab(1); };
    resetBtn.onClick = [this] { proc.setCurrentProgram(proc.getCurrentProgram()); syncSimple(); };
    content.addAndMakeVisible(resetBtn);
    static const int pcts[4] = { 25, 50, 75, 100 };
    for (int i = 0; i < 4; ++i) {
        auto& b = sizeBtn[i]; b.setButtonText(juce::String(pcts[i]) + "%"); b.setClickingTogglesState(true); b.setRadioGroupId(78);
        b.onClick = [this, i] { setScalePct(pcts[i]); }; content.addAndMakeVisible(b);
    }

    // perillas
    auto addKnobs = [this](const std::vector<UiSec>& secs, int tabIdx) {
        int si = 0;
        for (auto& sec : secs) {
            for (auto& uk : sec.k) {
                auto* prm = dynamic_cast<juce::RangedAudioParameter*>(proc.apvts.getParameter(uk.id));
                if (prm == nullptr) continue;
                const auto rg = prm->getNormalisableRange();
                const float mn = rg.start, mx = rg.end, span = mx - mn;
                const juce::String id(uk.id);
                const bool zero = id == "hpf" || id == "dsFreq" || id == "cRelease" || id == "dlyTime" || id == "revPre" || id == "mBassMono";
                const int dp = zero ? 0 : (span >= 60.f ? 0 : (span >= 12.f ? 1 : 2));
                const bool plus = mn < 0.f && id != "mGlueThr" ? true : (id == "mGlueThr");
                Knob k; k.id = id; k.tab = tabIdx; k.sec = si; k.hint = juce::String(juce::CharPointer_UTF8("\xe2\x86\x92 ")) + U8(uk.link);
                k.s = std::make_unique<juce::Slider>(juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow);
                k.s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 16);
                k.s->setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
                k.s->setMouseDragSensitivity(170);
                k.s->setTextBoxIsEditable(false);
                k.l = std::make_unique<juce::Label>(juce::String(), upperEs(U8(uk.label)));
                k.l->setJustificationType(juce::Justification::centred); k.l->setFont(juce::FontOptions(9.f, juce::Font::bold));
                k.l->setMinimumHorizontalScale(.7f);
                k.l->setInterceptsMouseClicks(false, false);
                k.a = std::make_unique<SA>(proc.apvts, id, *k.s);
                k.s->textFromValueFunction = [dp, plus](double v) { juce::String t(v, dp); return (plus && v > 0.0) ? "+" + t : t; };   // despues del attachment (si no, lo pisa)
                k.s->updateText();
                content.addAndMakeVisible(*k.s); content.addAndMakeVisible(*k.l);
                knobs.push_back(std::move(k));
            }
            ++si;
        }
    };
    addKnobs(uiTabVoz(), 0); addKnobs(uiTabMaster(), 1);
    buildSimple();
    advanced = (int)proc.apvts.state.getProperty("advanced", 0) != 0;

    // creditos
    content.addChildComponent(credits);
    credits.fn = [this](juce::Graphics& g) { paintCredits(g); };
    for (auto* c : { &thBox, &hmBox, &seBox }) credits.addAndMakeVisible(*c);
    thBox.addItem("Tema oscuro", 1); thBox.addItem("Tema natural", 2); thBox.addItem("Tema claro", 3);
    hmBox.addItem(U8("Autom\xc3\xa1tico"), 1); hmBox.addItem(U8("D\xc3\xad" "a"), 2); hmBox.addItem("Tarde", 3); hmBox.addItem("Noche", 4);
    seBox.addItem("Verano", 1); seBox.addItem(U8("Oto\xc3\xb1o"), 2); seBox.addItem("Invierno", 3); seBox.addItem("Primavera", 4);
    thBox.setSelectedId(theme + 1, juce::dontSendNotification);
    hmBox.setSelectedId(hmode + 1, juce::dontSendNotification);
    seBox.setSelectedId(season + 1, juce::dontSendNotification);
    thBox.onChange = [this] { applyTheme(thBox.getSelectedId() - 1); };
    hmBox.onChange = [this] { hmode = hmBox.getSelectedId() - 1; applyScene(); };
    seBox.onChange = [this] { season = seBox.getSelectedId() - 1; applyScene(); };
    credits.addAndMakeVisible(backBtn);
    backBtn.onClick = [this] { openCredits(false); };

    int pct = (int)proc.apvts.state.getProperty("uiScale", 100);
    if (pct != 25 && pct != 50 && pct != 75) pct = 100;
    setScalePct(pct);
    applyTheme(theme);
    applyScene();
    syncSimple();
    applyMode(advanced);
    startTimerHz(30);
}

RVEditor::~RVEditor() { stopTimer(); setLookAndFeel(nullptr); }

void RVEditor::loadImages() {
    imgTitle = juce::ImageFileFormat::loadFrom(BinaryData::title_png, (size_t)BinaryData::title_pngSize);
    imgIreko = juce::ImageFileFormat::loadFrom(BinaryData::ireko_png, (size_t)BinaryData::ireko_pngSize);
    imgFory = juce::ImageFileFormat::loadFrom(BinaryData::fory_png, (size_t)BinaryData::fory_pngSize);
    imgYeitaly = juce::ImageFileFormat::loadFrom(BinaryData::yeitaly_png, (size_t)BinaryData::yeitaly_pngSize);
}

void RVEditor::applyTheme(int t) {
    theme = juce::jlimit(0, 2, t);
    proc.apvts.state.setProperty("theme", theme, nullptr);
    look.setTheme(theme);
    thBox.setSelectedId(theme + 1, juce::dontSendNotification);
    const auto& th = rvTheme(theme);
    for (auto& k : knobs) {
        k.l->setColour(juce::Label::textColourId, th.txt);
        k.s->setColour(juce::Slider::textBoxTextColourId, th.value);
        k.s->repaint();
    }
    for (auto& k : sknobs) { k.l->setColour(juce::Label::textColourId, th.txt); k.s->setColour(juce::Slider::textBoxTextColourId, th.value); k.s->repaint(); }
    sendLookAndFeelChange();
    repaint();
}

void RVEditor::applyScene() {
    proc.apvts.state.setProperty("season", season, nullptr);
    proc.apvts.state.setProperty("hmode", hmode, nullptr);
    scene.setClip(SceneV2::clipFor(season, hmode));
}

void RVEditor::openCredits(bool on) {
    credits.setVisible(on);
    if (on) credits.toFront(false);
}

void RVEditor::setScalePct(int pct) {
    static const int pcts[4] = { 25, 50, 75, 100 };
    scalePct = pct;
    proc.apvts.state.setProperty("uiScale", pct, nullptr);
    for (int i = 0; i < 4; ++i) sizeBtn[i].setToggleState(pcts[i] == pct, juce::dontSendNotification);
    setSize(juce::roundToInt(kW * pct / 100.f), juce::roundToInt(kH * pct / 100.f));
}

void RVEditor::showTab(int t) {
    tab = t;
    tabVoz.setToggleState(t == 0, juce::dontSendNotification);
    tabMaster.setToggleState(t == 1, juce::dontSendNotification);
    for (auto& k : knobs) { const bool v = advanced && k.tab == t; k.s->setVisible(v); k.l->setVisible(v); }
    resized();
    panels.repaint();
}

void RVEditor::timerCallback() {
    scene.tick();
    const float l = proc.meterL.load(), r = proc.meterR.load();
    lvL += (l - lvL) * (l > lvL ? .6f : .15f);
    lvR += (r - lvR) * (r > lvR ? .6f : .15f);
    meter.repaint();
    const int cp = proc.getCurrentProgram();
    if (cp != lastProg) {                      // el host cambio de programa
        lastProg = cp;
        presetBox.setSelectedId(cp + 1, juce::dontSendNotification);
        season = rvPresetSeason(cp); hmode = 0;
        seBox.setSelectedId(season + 1, juce::dontSendNotification); hmBox.setSelectedId(1, juce::dontSendNotification);
        syncSimple();
        applyScene();
    }
}

// ---------------------------------------------------------------- dibujo
void RVEditor::paintPanels(juce::Graphics& g) {
    const auto& t = rvTheme(theme);
    // tarjeta superior derecha
    g.setColour(t.panelBg); g.fillRoundedRectangle(766.f, 12.f, 320.f, 112.f, 12.f);
    g.setColour(t.panelLine.withAlpha(.8f)); g.drawRoundedRectangle(766.f, 12.f, 320.f, 112.f, 12.f, 1.f);
    // consola
    g.setGradientFill(juce::ColourGradient(t.bg1, 0.f, 440.f, t.bg2, 0.f, (float)kH, false));
    g.fillRect(0, 440, kW, kH - 440);
    g.setColour(t.secBorder); g.drawHorizontalLine(440, 0.f, (float)kW);
    for (auto& b : boxes) {
        const bool chainOn = proc.apvts.getRawParameterValue(b.tab == 0 ? "vocalOn" : "masterOn")->load() > .5f;
        const float al = chainOn ? 1.f : .38f;
        g.setColour(t.secBg.withMultipliedAlpha(al)); g.fillRoundedRectangle(b.r.toFloat(), 10.f);
        g.setColour(t.secBorder.withMultipliedAlpha(al)); g.drawRoundedRectangle(b.r.toFloat(), 10.f, 1.f);
        g.setColour(t.accentHi.withMultipliedAlpha(al)); g.setFont(juce::FontOptions(10.f, juce::Font::bold));
        g.drawText(upperEs(b.name), b.r.getX() + 8, b.r.getY() + 3, b.r.getWidth() - 12, 14, juce::Justification::left);
    }
    g.setColour(t.hint);
    if (advanced) { g.setFont(juce::FontOptions(8.f)); for (auto& k : knobs) if (k.tab == tab) g.drawText(k.hint, k.hr, juce::Justification::centred); }
    else { g.setFont(juce::FontOptions(11.f)); for (auto& k : sknobs) g.drawText(k.hint, k.hr, juce::Justification::centred); }
}

void RVEditor::paintBrand(juce::Graphics& g) {
    if (imgTitle.isValid()) {
        const float h = 128.f, w = h * (float)imgTitle.getWidth() / (float)imgTitle.getHeight();
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(imgTitle, juce::Rectangle<float>(6.f, 4.f, w, h));
    }
    g.setFont(juce::FontOptions(11.f, juce::Font::bold));
    g.setColour(juce::Colours::black.withAlpha(.8f)); g.drawText(U8("VERSION 2 \xc2\xb7 VOCAL & MASTER SUITE"), 7, 140, 300, 14, juce::Justification::left);
    g.setColour(juce::Colour(0xffffaa70)); g.drawText(U8("VERSION 2 \xc2\xb7 VOCAL & MASTER SUITE"), 6, 139, 300, 14, juce::Justification::left);
}

void RVEditor::paintMeter(juce::Graphics& g) {
    const auto& t = rvTheme(theme);
    const float v[2] = { juce::jlimit(0.f, 1.f, lvL), juce::jlimit(0.f, 1.f, lvR) };
    for (int c = 0; c < 2; ++c) {
        const int x = 6 + c * 22;
        for (int i = 0; i < 24; ++i) {
            const bool on = (float)i / 24.f < v[c];
            const juce::Colour col = i >= 20 ? juce::Colour(0xffff4636) : (i >= 16 ? juce::Colour(0xffffc446) : juce::Colour(0xffff9646));
            g.setColour(on ? col : (theme == 2 ? juce::Colour(0xffd5d5dc) : juce::Colour(0xff3e2e3e)));
            g.fillRect((float)x, 206.f - (float)(i + 1) * 8.4f, 14.f, 6.f);
        }
        g.setColour(t.dim); g.setFont(juce::FontOptions(9.f, juce::Font::bold));
        g.drawText(c == 0 ? "L" : "R", x - 4, 208, 22, 12, juce::Justification::centred);
    }
}

void RVEditor::paintCredits(juce::Graphics& g) {
    const auto& t = rvTheme(theme);
    g.setGradientFill(juce::ColourGradient(t.credA, 550.f, 260.f, t.credB, 550.f, 260.f + 700.f, true));
    g.fillAll();
    // tarjeta de ajustes (arriba a la derecha)
    g.setColour(t.panelBg); g.fillRoundedRectangle(946.f, 10.f, 142.f, 122.f, 10.f);
    g.setColour(t.panelLine); g.drawRoundedRectangle(946.f, 10.f, 142.f, 122.f, 10.f, 1.f);
    g.setFont(juce::FontOptions(8.f, juce::Font::bold)); g.setColour(t.accentHi);
    g.drawText("TEMA", 946, 13, 142, 10, juce::Justification::centred);
    g.drawText("AMBIENTE", 946, 55, 142, 10, juce::Justification::centred);
    if (imgTitle.isValid()) {
        const float h = 190.f, w = h * (float)imgTitle.getWidth() / (float)imgTitle.getHeight();
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(imgTitle, juce::Rectangle<float>(550.f - w * .5f, 40.f, w, h));
    }
    g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.setColour(t.credHead);
    g.drawText(U8("VERSION 2 \xc2\xb7 VOCAL & MASTER SUITE"), 0, 238, kW, 14, juce::Justification::centred);
    struct Blk { const char* h; const char* p; };
    const Blk B[] = {
        { "UN PLUGIN DE", "by ireko" },
        { "IDEA, DIRECCI\xc3\x93N Y PRODUCCI\xc3\x93N", "by ireko" },
        { "ESTILOS DE LOS PRESETS MASTER", "Honda \xc2\xb7 Befocus 1 \xc2\xb7 Befocus 2 \xc2\xb7 Dichavate \xc2\xb7 El Bandolero\nMauro El C\xc3\xb3" "digo Secreto \xc2\xb7 Jefe White \xc2\xb7 Dave Produce\nDJ Perso \xc2\xb7 Ireko \xc2\xb7 DJ Brader \xc2\xb7 Cal Lybeats \xc2\xb7 DJ Pive" },
        { "ESCENA", "Escena ambientada en Cuba, no realista,\ninspirada en el videojuego GTA 6" },
        { "DISTRIBUCI\xc3\x93N", "\xc3\x9a" "nicamente distribuido por by ireko - Fory & Yeitaly" },
        { "GRACIAS", "A todos los que apoyan el reparto" } };
    int y = 276;
    for (auto& b : B) {
        g.setFont(juce::FontOptions(11.f, juce::Font::bold)); g.setColour(t.credHead);
        g.drawText(U8(b.h), 0, y, kW, 14, juce::Justification::centred);
        y += 20;
        g.setFont(juce::FontOptions(15.f)); g.setColour(t.credTxt);
        auto lines = juce::StringArray::fromLines(U8(b.p));
        for (auto& ln : lines) { g.drawText(ln, 0, y, kW, 22, juce::Justification::centred); y += 22; }
        y += 14;
    }
    // logos abajo a la derecha, juntos
    auto tint = [&](const juce::Image& im, juce::Rectangle<float> r) {
        if (!im.isValid()) return;
        g.setGradientFill(juce::ColourGradient(t.logoTop, 0.f, r.getY(), t.logoBot, 0.f, r.getBottom(), false));
        g.drawImage(im, r, juce::RectanglePlacement::centred, true);
    };
    const float cy = (float)kH - 24.f - 22.f;
    tint(imgIreko, { 856.f, cy - 21.f, 84.f, 42.f });
    tint(imgFory, { 950.f, cy - 17.f, 88.f, 34.f });
    tint(imgYeitaly, { 1048.f, cy - 22.f, 26.f, 44.f });
}

// ---------------------------------------------------------------- estado de la escena (V2: la escena es el video)
void RVEditor::resized() {
    content.setTransform(juce::AffineTransform::scale((float)getWidth() / (float)kW));
    content.setBounds(0, 0, kW, kH);
    scene.setBounds(0, 0, kW, 440);
    panels.setBounds(0, 0, kW, kH);
    brand.setBounds(14, 8, 300, 160);
    meter.setBounds(1034, 640, 60, 226);
    presetBox.setBounds(774, 20, 304, 30);
    vocalBtn.setBounds(774, 56, 149, 26); masterBtn.setBounds(929, 56, 149, 26);
    for (int i = 0; i < 4; ++i) sizeBtn[i].setBounds(774 + i * 77, 90, 71, 24);
    modeSimple.setBounds(16, 448, 90, 26); modeAdv.setBounds(112, 448, 100, 26);
    tabVoz.setBounds(240, 448, 70, 26); tabMaster.setBounds(316, 448, 84, 26);
    resetBtn.setBounds(960, 448, 124, 26);
    credits.setBounds(0, 0, kW, kH);
    thBox.setBounds(954, 24, 126, 26); hmBox.setBounds(954, 66, 126, 26); seBox.setBounds(954, 96, 126, 26);
    backBtn.setBounds(500, 770, 100, 34);

    boxes.clear();
    if (!advanced) {                                  // modo SIMPLE: perillas grandes
        const int cell = 138, secW[2] = { 4 * cell + 12, 3 * cell + 12 }, y = 510;
        int x = (kAvail - (secW[0] + secW[1] + 8)) / 2;
        const char* nm[2] = { "VOZ", "MASTER" };
        for (int g = 0; g < 2; ++g) {
            boxes.push_back({ juce::Rectangle<int>(x, y, secW[g], 240), nm[g], g });
            int c = 0;
            for (auto& k : sknobs) if (k.group == g) {
                const int kx = x + 6 + c * cell; ++c;
                k.l->setBounds(kx, y + 24, cell, 16);
                k.s->setBounds(kx + 4, y + 44, cell - 8, 172);
                k.hr = juce::Rectangle<int>(kx, y + 218, cell, 14);
            }
            x += secW[g] + 8;
        }
        panels.repaint();
        return;
    }
    // secciones de la pestana actual, repartidas en filas centradas
    const auto& secs = tab == 0 ? uiTabVoz() : uiTabMaster();
    std::vector<std::vector<int>> rows(1);
    int used = 0;
    for (int s = 0; s < (int)secs.size(); ++s) {
        const int w = (int)secs[(size_t)s].k.size() * kCell + 12;
        if (used > 0 && used + 8 + w > kAvail) { rows.emplace_back(); used = 0; }
        used += (used > 0 ? 8 : 0) + w; rows.back().push_back(s);
    }
    int y = kRow0;
    for (auto& row : rows) {
        int total = 0;
        for (int s : row) total += (int)secs[(size_t)s].k.size() * kCell + 12;
        total += ((int)row.size() - 1) * 8;
        int x = (kAvail - total) / 2;
        for (int s : row) {
            const int n = (int)secs[(size_t)s].k.size();
            boxes.push_back({ juce::Rectangle<int>(x, y, n * kCell + 12, kSecH), U8(secs[(size_t)s].name), tab });
            int c = 0;
            for (auto& k : knobs) if (k.tab == tab && k.sec == s) {
                const int kx = x + 6 + c * kCell; ++c;
                k.l->setBounds(kx, y + 17, kCell, 14);
                k.s->setBounds(kx + 2, y + 31, kCell - 4, 76);
                k.hr = juce::Rectangle<int>(kx, y + 108, kCell, 12);
            }
            x += n * kCell + 12 + 8;
        }
        y += kRowH;
    }
    panels.repaint();
}

// ---------------------------------------------------------------- modo simple
void RVEditor::buildSimple() {
    auto make = [this](const char* label, const char* hint, int group, const char* paramId, float pctScale, float init) {
        SKnob k; k.group = group; k.hint = U8(hint);
        k.s = std::make_unique<juce::Slider>(juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow);
        k.s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 18);
        k.s->setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        k.s->setMouseDragSensitivity(170); k.s->setTextBoxIsEditable(false);
        k.l = std::make_unique<juce::Label>(juce::String(), juce::String(label));
        k.l->setJustificationType(juce::Justification::centred); k.l->setFont(juce::FontOptions(13.f, juce::Font::bold));
        k.l->setInterceptsMouseClicks(false, false);
        if (paramId != nullptr) k.a = std::make_unique<SA>(proc.apvts, paramId, *k.s);
        else { k.s->setRange(0.0, 1.0, 0.01); k.s->setValue(init, juce::dontSendNotification); k.s->setDoubleClickReturnValue(true, init); }
        k.s->textFromValueFunction = [pctScale](double v) { return juce::String(juce::roundToInt((float)v * pctScale)) + "%"; };
        k.s->updateText();
        content.addAndMakeVisible(*k.s); content.addAndMakeVisible(*k.l);
        sknobs.push_back(std::move(k));
    };
    make("VOZ", "intensidad del preset", 0, nullptr, 100.f, 1.f);           // 0
    make("MAGIA", "brillo + saturacion", 0, nullptr, 100.f, 0.f);           // 1
    make("REVERB", "espacio", 0, "revMix", 100.f, 0.f);                    // 2
    make("DELAY", "eco", 0, "dlyMix", 100.f, 0.f);                         // 3
    make("MASTER", "intensidad del master", 1, nullptr, 100.f, 1.f);        // 4
    make("POTENCIA", "fuerza y volumen", 1, "mDrive", 100.f / 18.f, 0.f);   // 5
    make("ANCHO", "apertura estereo", 1, "mWidth", 100.f, 1.f);            // 6
    sknobs[0].s->onValueChange = [this] { if (!syncing) applyIntensity(0, (float)sknobs[0].s->getValue()); };
    sknobs[4].s->onValueChange = [this] { if (!syncing) applyIntensity(1, (float)sknobs[4].s->getValue()); };
    sknobs[1].s->onValueChange = [this] {
        if (syncing) return;
        const float m = (float)sknobs[1].s->getValue();
        auto set = [this](const char* id, float v) { if (auto* p = proc.apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); };
        set("satMix", m * 0.7f); set("satDrive", m * 10.f); set("eqAir", m * 4.f); set("eqPres", m * 3.f);
    };
}

void RVEditor::applyIntensity(int group, float amt) {
    Params p; rvApplyPreset(p, proc.getCurrentProgram());
    auto set = [this](const char* id, float v) { if (auto* prm = proc.apvts.getParameter(id)) prm->setValueNotifyingHost(prm->convertTo0to1(v)); };
    // los controles que tienen su propia perilla en el modo simple no se tocan aqui
#define X(id,nm,mn,mx,df,sk,sec) \
    if ((sec <= 6) == (group == 0) && std::string(#id) != "revMix" && std::string(#id) != "dlyMix" && std::string(#id) != "satMix" && std::string(#id) != "satDrive" \
        && std::string(#id) != "eqAir" && std::string(#id) != "eqPres" && std::string(#id) != "mDrive" && std::string(#id) != "mWidth") \
        set(#id, (float)(df) + (p.id - (float)(df)) * amt);
    RV_PARAMS(X)
#undef X
}

void RVEditor::syncSimple() {
    syncing = true;
    sknobs[0].s->setValue(1.0, juce::dontSendNotification);
    sknobs[4].s->setValue(1.0, juce::dontSendNotification);
    const float sm = proc.apvts.getRawParameterValue("satMix")->load();
    sknobs[1].s->setValue(juce::jlimit(0.f, 1.f, sm / 0.7f), juce::dontSendNotification);
    for (auto& k : sknobs) k.s->updateText();
    syncing = false;
}

void RVEditor::applyMode(bool adv) {
    advanced = adv;
    proc.apvts.state.setProperty("advanced", adv ? 1 : 0, nullptr);
    modeSimple.setToggleState(!adv, juce::dontSendNotification);
    modeAdv.setToggleState(adv, juce::dontSendNotification);
    tabVoz.setVisible(adv); tabMaster.setVisible(adv);
    for (auto& k : sknobs) { k.s->setVisible(!adv); k.l->setVisible(!adv); }
    showTab(tab);
}
