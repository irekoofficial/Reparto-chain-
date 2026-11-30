// Genera capturas reales de la interfaz en macOS (CoreGraphics) para revisar como se ve.
#include "PluginProcessor.h"
#ifdef RV_LITE
 #include "LiteEditor.h"
#else
 #include "PluginEditor.h"
#endif
int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI init;
    RVProcessor p; p.setCurrentProgram(1); p.meterLevel.store(0.45f);
    std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
    juce::MessageManager::getInstance()->runDispatchLoopUntil(600);
    auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
    juce::File f(argc > 1 ? argv[1] : "preview.png"); f.deleteFile(); juce::FileOutputStream o(f);
    juce::PNGImageFormat().writeImageToStream(img, o);
    printf("ok %dx%d\n", ed->getWidth(), ed->getHeight());
#ifndef RV_LITE
    {   // V2: creditos y los otros temas
        auto shot = [&](int theme, bool cred, const char* suffix, bool adv = false) {
            p.apvts.state.setProperty("theme", theme, nullptr);
            std::unique_ptr<juce::AudioProcessorEditor> e2(p.createEditor());
            if (adv) if (auto* r = dynamic_cast<RVEditor*>(e2.get())) r->showAdvancedForPreview(true);
            if (cred) if (auto* r = dynamic_cast<RVEditor*>(e2.get())) r->showCreditsForPreview();
            juce::MessageManager::getInstance()->runDispatchLoopUntil(500);
            auto im = e2->createComponentSnapshot(e2->getLocalBounds(), true, 1.0f);
            juce::File f2(juce::String(argc > 1 ? argv[1] : "preview.png").replace(".png", suffix)); f2.deleteFile(); juce::FileOutputStream o2(f2);
            juce::PNGImageFormat().writeImageToStream(im, o2);
        };
        shot(1, true, "-creditos-natural.png"); shot(0, true, "-creditos-oscuro.png"); shot(2, true, "-creditos-claro.png");
        shot(0, false, "-oscuro.png"); shot(2, false, "-claro.png"); shot(1, false, "-avanzado.png", true);
    }
#endif
    return 0;
}
