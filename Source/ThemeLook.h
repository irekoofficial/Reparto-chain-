#pragma once
// Estilo V2: tres temas (oscuro / natural / claro), perillas metalicas con aro de puntos y botones tipo pastilla.
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

#define U8(s) juce::String::fromUTF8(s)

struct RVTheme {
    juce::Colour bg1, bg2, secBg, secBorder, txt, dim, accent, accentHi, value, hint, ind;
    juce::Colour dotOn0, dotOn1, dotOff, bezel, bezelLine, panelBg, panelLine, pillBg, pillLine, pillTxt, pillOnTop, pillOnBot, pillOnTxt;
    juce::Colour credA, credB, logoTop, logoBot, credTxt, credHead;
};

inline const RVTheme& rvTheme(int i) {
    using C = juce::Colour;
    static const RVTheme T[3] = {
        // 0 oscuro
        { C(0xff111111), C(0xff050505), C(0x8c000000), C(0xff333333), C(0xffececec), C(0xff8a8a8a), C(0xffe9e9e9), C(0xffffffff), C(0xffffffff), C(0xff8a8a8a), C(0xffffffff),
          C(0xffffffff), C(0xffcfcfcf), C(0xff333333), C(0xff0c0c0c), C(0xff2b2b2b), C(0xbf000000), C(0xff444444), C(0xff141414), C(0xff3a3a3a), C(0xffbbbbbb), C(0xffe9e9e9), C(0xff9a9a9a), C(0xff111111),
          C(0xff1c1c1c), C(0xff030303), C(0xffffffff), C(0xff8a8a8a), C(0xffececec), C(0xffffffff) },
        // 1 natural
        { C(0xff171026), C(0xff0d0817), C(0x8c0a0612), C(0xff5b3d4a), C(0xfff4e4cf), C(0xff9d8890), C(0xffe07a40), C(0xffffb27a), C(0xffffb060), C(0xff9d8890), C(0xffff7a45),
          C(0xffff9646), C(0xffff3c82), C(0xff3a2b3c), C(0xff120d1a), C(0xff2b2133), C(0xc712081c), C(0xff5b3d4a), C(0xff1a1028), C(0xff55394a), C(0xffd9c4b0), C(0xffe07a40), C(0xffb4521f), C(0xfffff7ea),
          C(0xff2a1632), C(0xff0a0612), C(0xffffb27a), C(0xffb4521f), C(0xfff4e4cf), C(0xffffaa70) },
        // 2 claro
        { C(0xfffafafc), C(0xffe4e4ea), C(0xbfffffff), C(0xffc9c9d0), C(0xff1b1b22), C(0xff5f5f6b), C(0xffe0622a), C(0xffff9a55), C(0xffc4561f), C(0xff666666), C(0xffe0622a),
          C(0xffff9a55), C(0xffe0622a), C(0xffc8c8d0), C(0xffe9e9ee), C(0xffc0c0c8), C(0xd1ffffff), C(0xffc9c9d0), C(0xffffffff), C(0xffc0c0c8), C(0xff2a2a33), C(0xffff9a55), C(0xffe0622a), C(0xffffffff),
          C(0xffffffff), C(0xffe4e4ea), C(0xffe0622a), C(0xff8a3a12), C(0xff1b1b22), C(0xffc4561f) } };
    return T[juce::jlimit(0, 2, i)];
}

struct RVLook2 : public juce::LookAndFeel_V4 {
    using C = juce::Colour;
    int th = 1;
    const RVTheme& T() const { return rvTheme(th); }

    RVLook2() { setTheme(1); }

    void setTheme(int i) {
        th = juce::jlimit(0, 2, i);
        const auto& t = T();
        setColour(juce::ComboBox::backgroundColourId, t.pillBg);
        setColour(juce::ComboBox::textColourId, t.txt);
        setColour(juce::ComboBox::outlineColourId, t.pillLine);
        setColour(juce::ComboBox::arrowColourId, t.accentHi);
        setColour(juce::PopupMenu::backgroundColourId, th == 2 ? C(0xffffffff) : t.pillBg);
        setColour(juce::PopupMenu::textColourId, t.txt);
        setColour(juce::PopupMenu::headerTextColourId, t.accentHi);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, t.accent);
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::Slider::textBoxTextColourId, t.value);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::Label::textColourId, t.txt);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider&) override {
        const auto& t = T();
        const float cx = x + w * .5f, cy = y + h * .5f, R = juce::jmin(w, h) * .5f;
        const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
        const int N = 27;
        for (int i = 0; i < N; ++i) {                                   // aro de puntos
            const float ang = a0 + (a1 - a0) * (float)i / (float)(N - 1);
            const float px = cx + std::sin(ang) * R * .9f, py = cy - std::cos(ang) * R * .9f;
            const bool on = (float)i / (float)(N - 1) <= pos + 1e-4f;
            g.setColour(on ? t.dotOn0.interpolatedWith(t.dotOn1, (float)i / (float)N * .6f) : t.dotOff);
            g.fillEllipse(px - 1.7f, py - 1.7f, 3.4f, 3.4f);
        }
        const float rb = R * .76f;
        g.setColour(t.bezel); g.fillEllipse(cx - rb, cy - rb, rb * 2, rb * 2);
        g.setColour(t.bezelLine); g.drawEllipse(cx - rb, cy - rb, rb * 2, rb * 2, 1.6f);
        const float rc = R * .62f;
        g.setColour(C(0x88000000)); g.fillEllipse(cx - rc + 1, cy - rc + 3, rc * 2, rc * 2);          // sombra
        g.setGradientFill(juce::ColourGradient(C(0xffb7b2c0), cx - rc * .5f, cy - rc * .7f, C(0xff2a2630), cx + rc * .6f, cy + rc, true));
        g.fillEllipse(cx - rc, cy - rc, rc * 2, rc * 2);                                              // tapa metalica
        g.setColour(C(0x55ffffff)); g.drawEllipse(cx - rc, cy - rc, rc * 2, rc * 2, 1.f);
        for (int i = 0; i < 24; ++i) {                                                               // ranuras
            const float an = (float)i * juce::MathConstants<float>::twoPi / 24.f, s = std::sin(an), c = -std::cos(an);
            g.setColour(C(0x30000000)); g.drawLine(cx + s * (rc - 4), cy + c * (rc - 4), cx + s * (rc - 1), cy + c * (rc - 1), 1.f);
        }
        const float a = a0 + pos * (a1 - a0), s = std::sin(a), c = -std::cos(a);
        g.setColour(t.ind.withAlpha(.35f)); g.drawLine(cx + s * R * .2f, cy + c * R * .2f, cx + s * R * .57f, cy + c * R * .57f, 5.f);
        g.setColour(t.ind); g.drawLine(cx + s * R * .2f, cy + c * R * .2f, cx + s * R * .57f, cy + c * R * .57f, 3.f);
    }

    static void pill(juce::Graphics& g, juce::Rectangle<float> r, const RVTheme& t, bool on, bool hover) {
        const float rad = r.getHeight() * .5f;
        if (on) g.setGradientFill(juce::ColourGradient(t.pillOnTop, 0, r.getY(), t.pillOnBot, 0, r.getBottom(), false));
        else g.setColour(t.pillBg);
        g.fillRoundedRectangle(r, rad);
        g.setColour(on ? t.accentHi : t.pillLine.brighter(hover ? .3f : 0.f)); g.drawRoundedRectangle(r, rad, 1.3f);
    }
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hover, bool) override {
        pill(g, b.getLocalBounds().toFloat().reduced(1.f), T(), b.getToggleState(), hover);
    }
    void drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool) override {
        g.setFont(juce::FontOptions(b.getHeight() < 26 ? 11.5f : 12.5f, juce::Font::bold));
        g.setColour(b.getToggleState() ? T().pillOnTxt : T().pillTxt);
        g.drawText(b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }
    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& cb) override {
        const auto& t = T();
        auto r = juce::Rectangle<float>(0, 0, (float)w, (float)h).reduced(1.f);
        g.setColour(t.pillBg); g.fillRoundedRectangle(r, 8.f);
        g.setColour(t.pillLine); g.drawRoundedRectangle(r, 8.f, 1.2f);
        juce::Path p; p.addTriangle((float)w - 22, h * .40f, (float)w - 10, h * .40f, (float)w - 16, h * .62f);
        g.setColour(cb.findColour(juce::ComboBox::arrowColourId)); g.fillPath(p);
    }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::Font(juce::FontOptions(13.f, juce::Font::bold)); }
    void positionComboBoxText(juce::ComboBox& cb, juce::Label& l) override {
        l.setBounds(8, 1, cb.getWidth() - 30, cb.getHeight() - 2); l.setFont(getComboBoxFont(cb));
    }
};
