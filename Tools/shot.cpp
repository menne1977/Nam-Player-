// Nur fuer Entwicklung: rendert das Fenster in PNG-Dateien (Linux, mit xvfb-run)
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/UI/SplashScreen.h"
#include "../Source/UI/UiSettings.h"
#include "../Source/UI/Tone3000Window.h"
#include "../Source/UI/BlockEditor.h"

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
    // TONE3000-Fenster (offline-Liste mit Testdaten), normal und vergroessert
    {
        auto nam = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player/NAM/TONE3000");
        nam.getChildFile ("Marshall JCM800 Test").createDirectory();
        nam.getChildFile ("Marshall JCM800 Test/Crunch.nam").replaceWithText ("{}");
        nam.getChildFile ("Marshall JCM800 Test/Lead.nam").replaceWithText ("{}");
        nam.getChildFile ("Boss SD-1 Test").createDirectory();
        nam.getChildFile ("Boss SD-1 Test/Drive 5.nam").replaceWithText ("{}");
        auto panel = dtm::Tone3000::createPanelForTest (*tp);
        auto* win = panel.get();
        if (win != nullptr)
        {
            auto* c = win;
            std::function<juce::ComboBox*(juce::Component*)> firstCombo = [&] (juce::Component* x) -> juce::ComboBox*
            {
                if (auto* cb = dynamic_cast<juce::ComboBox*> (x)) if (cb->getNumItems() == 5 && cb->getItemText (4).startsWith ("Gespeichert")) return cb;
                for (auto* ch : x->getChildren()) if (auto* r = firstCombo (ch)) return r;
                return nullptr;
            };
            if (auto* cb = firstCombo (c)) cb->setSelectedId (5, juce::sendNotificationSync);
            std::function<juce::ListBox*(juce::Component*)> firstList = [&] (juce::Component* x) -> juce::ListBox*
            {
                if (auto* lb = dynamic_cast<juce::ListBox*> (x)) return lb;
                for (auto* ch : x->getChildren()) if (auto* r = firstList (ch)) return r;
                return nullptr;
            };
            if (auto* lb = firstList (c)) lb->selectRow (1);
            save (*c, "t3k.png");
            if (auto* b = dynamic_cast<juce::Button*> (find (c, "A+"))) { b->onClick(); b->onClick(); b->onClick(); }
            c->setSize (1200, 800);
            save (*c, "t3k_gross.png");
            if (auto* b = dynamic_cast<juce::Button*> (find (c, "A-"))) { b->onClick(); b->onClick(); b->onClick(); }
        }
        else std::cerr << "kein TONE3000-Fenster\n";
    }
    // Design "Studio Blau" testen
    dtm::UiSettings::applySkin (dtm::UiSettings::builtinSkins()[1]);
    if (auto* te = dynamic_cast<dtm::TitanEditor*> (ed.get())) te->refreshColoursForTest();
    save (*ed, "skin_blau.png");
    dtm::UiSettings::resetColours();
    if (auto* te = dynamic_cast<dtm::TitanEditor*> (ed.get())) te->refreshColoursForTest();

    // Design mit eigenen Grafiken: Vorlage schreiben, Bilder auffaellig einfaerben, laden
    {
        const auto dir = dtm::UiSettings::writeSkinTemplate (ed->createComponentSnapshot (ed->getLocalBounds()));
        auto paintImg = [&] (const char* name, int w, int h, juce::Colour a, juce::Colour b)
        {
            juce::Image im (juce::Image::ARGB, w, h, true);
            juce::Graphics g (im);
            g.setGradientFill (juce::ColourGradient (a, 0, 0, b, (float) w, (float) h, false));
            g.fillAll();
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            for (int x = 0; x < w; x += 40) g.drawLine ((float) x, 0, (float) x + h, (float) h, 6.0f);
            juce::FileOutputStream os (dir.getChildFile (name)); os.setPosition (0); os.truncate();
            juce::PNGImageFormat().writeImageToStream (im, os);
        };
        paintImg ("hintergrund.png", 1280, 920, juce::Colour (0xff3a1f5c), juce::Colour (0xff0d3b4a));
        dir.getChildFile ("kopfleiste.png").deleteFile();
        dir.getChildFile ("kette.png").deleteFile();
        dir.getChildFile ("bedienfeld.png").deleteFile();
        juce::String err;
        const bool ok = dtm::UiSettings::loadSkinFile (dir.getChildFile ("design.dtmskin"), err);
        std::cerr << "Design mit Bildern: " << (ok ? "ok" : "FEHLER") << " " << err << "\n";
        if (auto* te = dynamic_cast<dtm::TitanEditor*> (ed.get())) te->refreshColoursForTest();
        save (*ed, "skin_bilder.png");
        dtm::UiSettings::clearSkinImages();
        if (auto* te = dynamic_cast<dtm::TitanEditor*> (ed.get())) te->refreshColoursForTest();
    }

    // VST-Block: grosser Knopf "VST-Fenster oeffnen"
    {
        tp->setSlotType (0, dtm::BlockType::Plugin);
        std::function<dtm::BlockEditor*(juce::Component*)> findBE = [&] (juce::Component* x) -> dtm::BlockEditor*
        {
            if (auto* b = dynamic_cast<dtm::BlockEditor*> (x)) return b;
            for (auto* ch : x->getChildren()) if (auto* r = findBE (ch)) return r;
            return nullptr;
        };
        if (auto* tb = dynamic_cast<juce::Button*> (find (ed.get(), "BLOCK"))) if (tb->onClick) tb->onClick();
        if (auto* be = findBE (ed.get())) { be->setVisible (true); be->setSlot (0); be->rebuild (true); }
        save (*ed, "vst_block.png");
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
