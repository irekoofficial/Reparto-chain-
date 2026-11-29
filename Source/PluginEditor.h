#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "ThemeLook.h"
#include "SceneV2.h"
#include "UiLayout.h"

class RVEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit RVEditor(RVProcessor&);
    ~RVEditor() override;
    void resized() override;
    void showCreditsForPreview() { openCredits(true); }
private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    struct Knob { std::unique_ptr<juce::Slider> s; std::unique_ptr<juce::Label> l; std::unique_ptr<SA> a; juce::String id, hint; int tab = 0, sec = 0; juce::Rectangle<int> hr; };
    struct Box { juce::Rectangle<int> r; juce::String name; int tab = 0; };
    struct Layer : juce::Component {
        std::function<void(juce::Graphics&)> fn; std::function<void(const juce::MouseEvent&)> down;
        void paint(juce::Graphics& g) override { if (fn) fn(g); }
        void mouseDown(const juce::MouseEvent& e) override { if (down) down(e); }
    };
    struct Credits : juce::Component {
        std::function<void(juce::Graphics&)> fn; std::function<void()> close;
        void paint(juce::Graphics& g) override { if (fn) fn(g); }
        void mouseDown(const juce::MouseEvent&) override {}
    };

    void timerCallback() override;
    void applyTheme(int t);
    void applyScene();
    void showTab(int t);
    void setScalePct(int pct);
    void openCredits(bool on);
    void paintPanels(juce::Graphics&);
    void paintBrand(juce::Graphics&);
    void paintCredits(juce::Graphics&);
    void paintMeter(juce::Graphics&);
    void loadImages();

    RVProcessor& proc;
    RVLook2 look;
    struct Content : juce::Component {} content;
    SceneV2 scene;
    Layer panels, brand, meter;
    Credits credits;
    juce::ComboBox presetBox, thBox, hmBox, seBox;
    juce::TextButton vocalBtn{ "CADENA VOZ" }, masterBtn{ "CADENA MASTER" }, tabVoz{ "VOZ" }, tabMaster{ "MASTER" }, resetBtn{ U8("Restablecer") }, backBtn{ "Volver" };
    juce::TextButton sizeBtn[4];
    std::unique_ptr<BA> vocalAtt, masterAtt;
    std::vector<Knob> knobs;
    std::vector<Box> boxes;
    juce::Image imgTitle, imgIreko, imgFory, imgYeitaly;
    int tab = 0, scalePct = 100, theme = 1, season = 0, hmode = 0, lastProg = -1;
    float lvL = 0.f, lvR = 0.f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RVEditor)
};
