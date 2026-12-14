// Nur fuer Entwicklung: rendert das Fenster in PNG-Dateien (Linux, mit xvfb-run)
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/UI/SplashScreen.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp/shots");
    outDir.createDirectory();
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    p->setPlayConfigDetails (2, 2, 48000.0, 256);
    p->prepareToPlay (48000.0, 256);
    auto* tp = dynamic_cast<dtm::TitanProcessor*> (p.get());
    dtm::NamSplash::shownThisSession = true;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditorIfNeeded());
    ed->setSize (1280, 920);
    auto save = [&] (juce::Component& c, const juce::String& name)
    {
        auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
        juce::FileOutputStream os (outDir.getChildFile (name));
        os.setPosition (0); os.truncate();
        juce::PNGImageFormat().writeImageToStream (img, os);
    };
    // Split-Rack zeigen: Parallel-Vorlage, Pegel durchschicken
    tp->splitParam ("sp_on")->setValueNotifyingHost (1.0f);

    save (*ed, "main.png");
    // Tab umschalten ueber Klick auf Split-Tab (Kinder durchsuchen)
    std::function<juce::Component*(juce::Component*, const juce::String&)> find = [&] (juce::Component* c, const juce::String& txt) -> juce::Component*
    {
        if (auto* b = dynamic_cast<juce::TextButton*> (c)) if (b->getButtonText().startsWith (txt)) return b;
        for (auto* ch : c->getChildren()) if (auto* r = find (ch, txt)) return r;
        return nullptr;
    };
    if (auto* b = dynamic_cast<juce::Button*> (find (ed.get(), "SPLIT-RACK"))) if (b->onClick) b->onClick();

    // Audio durchschicken, damit Pegel etwas zeigen
    juce::AudioBuffer<float> buf (2, 256);
    juce::MidiBuffer midi;
    for (int k = 0; k < 200; ++k)
    {
        for (int i = 0; i < 256; ++i) { const float v = 0.5f * std::sin (0.05f * (float) (k * 256 + i)); buf.setSample (0, i, v); buf.setSample (1, i, v); }
        p->processBlock (buf, midi);
    }

    save (*ed, "split.png");
    {
        std::function<juce::Component*(juce::Component*)> findPanel = [&] (juce::Component* c) -> juce::Component*
        {
            if (dynamic_cast<dtm::SplitPanel*> (c)) return c;
            for (auto* ch : c->getChildren()) if (auto* r = findPanel (ch)) return r;
            return nullptr;
        };
        if (auto* sp = findPanel (ed.get())) save (*sp, "split_full.png");
    }
    ed->setSize (640, 460);

    save (*ed, "split_half.png");
    // Startbild
    dtm::NamSplash sp;
    sp.setSize (1280, 920);
    {
        juce::Image img (juce::Image::ARGB, 1280, 920, true);
        juce::Graphics g (img);
        g.fillAll (juce::Colours::black);
        dtm::NamSplash::drawLogo (g, { 0, 0, 1280, 920 }, 0.35f);
        juce::FileOutputStream os (outDir.getChildFile ("splash.png"));
        os.setPosition (0); os.truncate();
        juce::PNGImageFormat().writeImageToStream (img, os);
    }
    ed.reset();
    return 0;
}
