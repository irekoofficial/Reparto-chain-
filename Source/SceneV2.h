#pragma once
// Escena V2: Malecon de La Habana (no realista, inspirada en un videojuego). Reproduce en bucle los cuadros
// pre-renderizados que van dentro del plugin (BinaryData), con mezcla entre cuadros para que no se note el corte.
#include <juce_gui_basics/juce_gui_basics.h>
#include <BinaryData.h>
#include <map>
#include <cmath>

class SceneV2 : public juce::Component {
public:
    // 0 verano, 1 otono, 2 invierno, 3 primavera, 4 noche
    struct Clip { const char* name; int n; double fps; };
    static const Clip& clip(int i) {
        static const Clip C[5] = { { "verano", 87, 12.0 }, { "otono", 152, 8.0 }, { "invierno", 87, 12.0 }, { "primavera", 87, 12.0 }, { "noche", 15, 12.0 } };
        return C[juce::jlimit(0, 4, i)];
    }
    // estaciones: 0 verano 1 otono 2 invierno 3 primavera ; modo: 0 auto 1 dia 2 tarde 3 noche
    static int clipFor(int season, int mode) {
        if (mode == 0) return season;
        if (mode == 3) return 4;
        if (mode == 2) return 2;
        return (season == 3 || season == 2) ? 3 : 0;
    }

    SceneV2() { setInterceptsMouseClicks(false, false); setOpaque(true); }

    void setClip(int c) { current = juce::jlimit(0, 4, c); }

    void tick() { repaint(); }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff1a1020));
        const auto& c = clip(current);
        const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
        double p = std::fmod(t * c.fps, (double)c.n);
        const int a = (int)std::floor(p);
        const float f = (float)(p - a);
        auto i0 = frame(current, a), i1 = frame(current, (a + 1) % c.n);
        if (!i0.isValid()) return;
        const float W = (float)getWidth(), H = (float)getHeight();
        const float dh = W * (float)i0.getHeight() / (float)i0.getWidth();
        const juce::Rectangle<float> dst(0.f, H - dh, W, dh);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.setOpacity(1.f);
        g.drawImage(i0, dst);
        if (f > .01f && i1.isValid()) { g.setOpacity(f); g.drawImage(i1, dst); }
    }

private:
    juce::Image frame(int clipIdx, int idx) {
        const int key = clipIdx * 1000 + idx;
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;
        if (cache.size() > 10) cache.clear();
        juce::String nm = juce::String(clip(clipIdx).name) + "_" + juce::String(idx).paddedLeft('0', 3) + "_jpg";
        int sz = 0;
        const char* d = BinaryData::getNamedResource(nm.toRawUTF8(), sz);
        juce::Image img;
        if (d != nullptr && sz > 0) img = juce::ImageFileFormat::loadFrom(d, (size_t)sz);
        cache[key] = img;
        return img;
    }
    int current = 0;
    std::map<int, juce::Image> cache;
};
