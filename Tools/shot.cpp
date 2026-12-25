// Nur fuer Entwicklung: rendert das Fenster in PNG-Dateien (Linux, mit xvfb-run)
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/UI/SplashScreen.h"
#include "../Source/UI/UiSettings.h"
#include "../Source/UI/Tone3000Window.h"
#include "../Source/UI/BlockEditor.h"
#include "../Source/DSP/IrBank.h"
#include "../Source/Core/RigBundle.h"
#include "../Source/DSP/NamSetBlock.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    juce::Logger::setCurrentLogger (nullptr);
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


    // ---- Dual-Kanal: Signal nur links -> nur Kanal A; nur rechts -> nur Kanal B; Cross mischt
    {
        auto rms = [] (const juce::AudioBuffer<float>& b, int ch) { return b.getRMSLevel (ch, 0, b.getNumSamples()); };
        auto run = [&] (float l, float r, float& oL, float& oR)
        {
            juce::AudioBuffer<float> b (2, 256);
            juce::MidiBuffer m;
            oL = oR = 0.0f;
            for (int k = 0; k < 120; ++k)
            {
                for (int i = 0; i < 256; ++i)
                {
                    const float v = std::sin (0.06f * (float) (k * 256 + i));
                    b.setSample (0, i, l * v); b.setSample (1, i, r * v);
                }
                p->processBlock (b, m);
                if (k > 60) { oL = std::max (oL, rms (b, 0)); oR = std::max (oR, rms (b, 1)); }
            }
        };
        float a, c;
        tp->globalParam ("dual")->setValueNotifyingHost (1.0f);
        tp->globalParam ("dout")->setValueNotifyingHost (1.0f);   // A links / B rechts
        run (0.3f, 0.0f, a, c);  juce::Logger::writeToLog (juce::String ("DUAL nur links : L ") + juce::String (a, 4) + "  R " + juce::String (c, 4));
        run (0.0f, 0.3f, a, c);  juce::Logger::writeToLog (juce::String ("DUAL nur rechts: L ") + juce::String (a, 4) + "  R " + juce::String (c, 4));
        tp->globalParam ("dcross")->setValueNotifyingHost (1.0f);
        run (0.3f, 0.0f, a, c);  juce::Logger::writeToLog (juce::String ("DUAL Cross=1 nur links : L ") + juce::String (a, 4) + "  R " + juce::String (c, 4));
        tp->globalParam ("dcross")->setValueNotifyingHost (0.0f);
        tp->globalParam ("dout")->setValueNotifyingHost (0.0f);   // Summe
        run (0.3f, 0.3f, a, c);  juce::Logger::writeToLog (juce::String ("DUAL Summe beide: L ") + juce::String (a, 4) + "  R " + juce::String (c, 4));
        tp->globalParam ("dual")->setValueNotifyingHost (0.0f);
        run (0.3f, 0.0f, a, c);  juce::Logger::writeToLog (juce::String ("Dual AUS nur links: L ") + juce::String (a, 4) + "  R " + juce::String (c, 4));

        // Zustand: speichern und wieder laden (Kanal B muss mitkommen)
        tp->getChannelB()->loadPreset (juce::jmin (3, tp->getChannelB()->getPresets().size() - 1));
        const auto nameB = tp->getChannelB()->getCurrentPresetName();
        tp->globalParam ("dual")->setValueNotifyingHost (1.0f);
        juce::MemoryBlock mb;
        tp->getStateInformation (mb);
        tp->getChannelB()->loadPreset (0);
        tp->setStateInformation (mb.getData(), (int) mb.getSize());
        tp->pumpMessageThread();
        juce::Logger::writeToLog ("DUAL Zustand Kanal B vorher '" + nameB + "' nachher '" + tp->getChannelB()->getCurrentPresetName() + "', dual=" + juce::String (tp->isDual() ? 1 : 0));
        if (auto* te = dynamic_cast<dtm::TitanEditor*> (ed.get())) te->testShow (0, "kanalb");
        save (*ed, "dual_b.png");
        if (auto* te = dynamic_cast<dtm::TitanEditor*> (ed.get())) te->testShow (0, "dual");
        if (auto* b = dynamic_cast<juce::Button*> (find (ed.get(), "KANAL A"))) if (b->onClick) b->onClick();
        save (*ed, "dual_a.png");
        if (auto* te = dynamic_cast<dtm::TitanEditor*> (ed.get())) te->testShow (0, "calib");
        save (*ed, "calib.png");
        if (auto* te = dynamic_cast<dtm::TitanEditor*> (ed.get()))
        {
            if (auto* o = find (ed.get(), juce::String::fromUTF8 ("Schlie\xc3\x9f""en"))) if (auto* bt = dynamic_cast<juce::Button*> (o)) if (bt->onClick) bt->onClick();
            te->testShow (0, "doppel");
            save (*ed, "doppel.png");
        }
    }

    // ---- Abhoer-Korrektur: Rosa-Rauschen-aehnliches Signal, Pegel je Profil
    {
        for (int prof = 0; prof < dtm::MonitorEq::numProfiles; ++prof)
        {
            auto* mp = tp->globalParam ("monitor");
            mp->setValueNotifyingHost (mp->convertTo0to1 ((float) prof));
            juce::Random rnd (7);
            juce::AudioBuffer<float> b (2, 256);
            juce::MidiBuffer m;
            float lo = 0, hi = 0, tot = 0; bool bad = false;
            for (int k = 0; k < 80; ++k)
            {
                for (int i = 0; i < 256; ++i) { const float v = 0.1f * (rnd.nextFloat() - 0.5f); b.setSample (0, i, v); b.setSample (1, i, v); }
                p->processBlock (b, m);
                for (int i = 0; i < 256; ++i) if (! std::isfinite (b.getSample (0, i))) bad = true;
                if (k > 40) tot += b.getRMSLevel (0, 0, 256);
            }
            juce::Logger::writeToLog ("MONITOR " + juce::String (dtm::MonitorEq::profileName (prof)) + " Pegel " + juce::String (tot, 3) + (bad ? " NAN!" : " ok"));
            juce::ignoreUnused (lo, hi);
        }
        tp->globalParam ("monitor")->setValueNotifyingHost (0.0f);
    }

    // ---- Verzoegerung echt messen: gleiche Box als WAV / AIFF / umbenannt, mit und ohne "Vorlauf entfernen"
    for (int kind = 0; kind < 5; ++kind)
        for (bool trim : { false, true })
        {
            const double fr = kind == 4 ? 96000.0 : kind == 3 ? 44100.0 : 48000.0;
            const char* ext[] = { "wav", "aif", "sdir", "aif", "irs" };
            auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("lauf." + juce::String (ext[kind]));
            f.deleteFile();
            {   // 50 ms Vorlauf mit Grundrauschen -60 dB, dann eine boxaehnliche Antwort
                juce::Random r (3);
                const int lead = (int) (0.05 * fr);
                juce::AudioBuffer<float> b (1, lead + (int) (0.1 * fr));
                for (int i = 0; i < b.getNumSamples(); ++i)
                {
                    const double t = (i - lead) / fr;
                    b.setSample (0, i, 0.001f * (r.nextFloat() - 0.5f) + (i < lead ? 0.0f : 0.9f * (float) (std::exp (-t * 900.0) * std::cos (6000.0 * t))));
                }
                juce::WavAudioFormat wf; juce::AiffAudioFormat af;
                juce::AudioFormat& fmt = (kind >= 1 && kind <= 3) ? (juce::AudioFormat&) af : (juce::AudioFormat&) wf;
                std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
                std::unique_ptr<juce::AudioFormatWriter> wr (fmt.createWriterFor (os.get(), fr, 1, 24, {}, 0));
                if (wr != nullptr) { os.release(); wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
            }
            dtm::IrBank::setTrimLead (trim);
            dtm::IrBank bank; bank.prepare (48000.0, 256);
            juce::String err;
            const bool ok = bank.loadIR (0, f, err);
            for (int w = 0; w < 10; ++w) juce::Thread::sleep (50);
            float rl[dtm::IrBank::kNumParams] = {};
            rl[dtm::IrBank::pLowCut] = 20.0f; rl[dtm::IrBank::pHighCut] = 20000.0f;
            std::vector<float> in (256), oL (256), oR (256);
            int at = -1; float pk = 0;
            for (int k = 0; k < 160; ++k)
            {
                std::fill (in.begin(), in.end(), 0.0f);
                if (k == 80) in[0] = 1.0f;
                bank.process (in.data(), oL.data(), oR.data(), 256, rl);
                for (int i = 0; i < 256; ++i) if (k >= 80 && std::abs (oL[(size_t) i]) > pk) { pk = std::abs (oL[(size_t) i]); at = (k - 80) * 256 + i; }
            }
            juce::Logger::writeToLog ("VERZUG " + juce::String (ext[kind]) + " " + juce::String (fr, 0) + " Hz, Vorlauf entfernen " + (trim ? "an " : "aus") + ": geladen " + juce::String ((int) ok) + ", "
                                      + juce::String (at / 48.0, 2) + " ms " + err);
        }
    {
        auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("kemper.kipr");
        f.replaceWithText ("kein audio, kein audio, kein audio");
        dtm::IrBank bank; juce::String err;
        juce::Logger::writeToLog ("FORMAT kipr: geladen " + juce::String ((int) bank.loadIR (0, f, err)) + " | " + err);
        for (int act = 1; act < 16; ++act)
        {
            const bool on[4] = { (act & 1) != 0, (act & 2) != 0, (act & 4) != 0, (act & 8) != 0 };
            float worst = 0, badSum = 0, last[4] = {};
            for (int k = 0; k <= 2000; ++k)
            {
                float w[4]; dtm::IrBank::morphWeights (-100.0f + 0.1f * k, 100.0f - 0.02f * (2000 - k) * 0.05f, on, w);
                badSum = std::max (badSum, std::abs (w[0] + w[1] + w[2] + w[3] - 1.0f));
                for (int i = 0; i < 4; ++i) { if (k > 0) worst = std::max (worst, std::abs (w[i] - last[i])); if (! on[i] && w[i] != 0.0f) badSum = 9; last[i] = w[i]; }
            }
            if (badSum > 0.001f || worst > 0.05f) juce::Logger::writeToLog ("ECKEN FEHLER Boxen " + juce::String (act) + " Summe " + juce::String (badSum, 4) + " Sprung " + juce::String (worst, 3));
        }
        juce::Logger::writeToLog ("ECKEN geprueft");
    }
    // ---- Bild Vier-Ecken-Feld
    if (auto* te = dynamic_cast<dtm::TitanEditor*> (ed.get()))
    {
        int sl = -1;
        for (int i = 0; i < dtm::kNumSlots && sl < 0; ++i) if (tp->getSlotType (i) == dtm::BlockType::IrLoader) sl = i;
        if (sl < 0) { sl = 5; for (auto& v : dtm::BlockRegistry::get().variants()) if (v.type == dtm::BlockType::IrLoader) { tp->setSlotVariant (sl, v); break; } }
        juce::String err;
        for (int b : { 0, 1, 3 }) tp->loadSlotIr (sl, b, juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (b == 0 ? "lauf.wav" : b == 1 ? "lauf.aif" : "lauf.sdir"), err);
        auto setr = [&] (int p, float v) { tp->getSlotParam (sl, p)->setValueNotifyingHost (dtm::BlockRegistry::get().info (dtm::BlockType::IrLoader).params[(size_t) p].toNorm (v)); };
        setr (dtm::IrBank::pMode, 1.0f); setr (dtm::IrBank::pOpenClosed, 30.0f); setr (dtm::IrBank::pNearFar, -40.0f);
        const auto old = ed->getBounds();
        ed->setSize (1280, 920);
        te->testShow (sl, "");
        save (*ed, "irblock.png");
        te->testShow (sl, "split");
        {
            std::function<dtm::SplitPanel* (juce::Component*)> fs = [&fs] (juce::Component* c) -> dtm::SplitPanel* { if (auto* q = dynamic_cast<dtm::SplitPanel*> (c)) return q; for (auto* k : c->getChildren()) if (auto* q = fs (k)) return q; return nullptr; };
            if (auto* q = fs (ed.get())) save (*q, "irsplit.png");
        }
        te->testShow (sl, "");
        te->testShow (sl, "irfeld");
        save (*ed, "irfeld.png");
        ed->setBounds (old);
    }

    // ---- Testton: Pegel muss trotz Abhoer-Korrektur, Auto-Klang und Doppel-Spur genau 0.126 sein
    {
        auto set = [tp] (const char* id, float v) { auto* q = tp->globalParam (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        set ("monitor", 7.0f); set ("dbl", 1.0f);
        tp->getAutoTone().fromString ("1;6,6,6,6,6,6,6,6");
        juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m;
        auto run = [&] (float amp) { float pk = 0; for (int k = 0; k < 80; ++k) { for (int i = 0; i < 256; ++i) { const float v = amp * (float) std::sin (0.13 * (k * 256 + i)); b.setSample (0, i, v); b.setSample (1, i, v); } p->processBlock (b, m); if (k > 30) pk = std::max (pk, b.getMagnitude (0, 256)); } return pk; };
        tp->setTestTone (true);
        const float tone = run (0.0f);
        tp->setTestTone (false);
        set ("monitor", 0.0f); set ("dbl", 0.0f);
        const float loud = run (0.9f);
        juce::Logger::writeToLog ("TESTTON Spitze " + juce::String (tone, 4) + " (soll 0.1260) | Auto-Klang laut: Spitze " + juce::String (loud, 3) + " (muss < 1 sein)");
        tp->getAutoTone().clear();
    }

    // ---- Kopfhoerer-Kurven: Frequenzgang des Filters ausgeben (Vergleich mit AutoEq-Messdaten)
    for (int prof : { 1, 2, 7 })
    {
        dtm::MonitorEq eq; eq.prepare (48000.0);
        float z[64] = {}, z2[64] = {};
        eq.process (z, z2, 64, prof, 1.0f);
        juce::String o;
        for (double f : { 30.0, 60.0, 100.0, 150.0, 200.0, 500.0, 1000.0, 2000.0, 3000.0, 4000.0, 6000.0, 8000.0, 10000.0, 12000.0 }) o += " " + juce::String (f, 0) + ":" + juce::String (eq.responseDb (f) - eq.preampDb(), 2);
        juce::Logger::writeToLog ("KURVE " + juce::String (prof) + " Absenkung " + juce::String (eq.preampDb(), 2) + " dB |" + o);
    }

    // ---- Doppel-Spur Schwanken: Dauerton, Pegelverhaeltnis links/rechts ueber 6 s
    for (float wob : { 0.0f, 0.5f, 1.0f })
    {
        dtm::DoubleTrack d; d.prepare (48000.0);
        double ph = 0; float mn = 1e9f, mx = -1e9f;
        for (int k = 0; k < 1150; ++k)
        {
            float L[256], R[256]; double eL = 0, eR = 0;
            for (int i = 0; i < 256; ++i) { L[i] = R[i] = 0.3f * (float) std::sin (ph); ph += juce::MathConstants<double>::twoPi * 440.0 / 48000.0; }
            d.process (L, R, 256, 12.0f, 0.7f, wob);
            for (int i = 0; i < 256; ++i) { eL += L[i] * L[i]; eR += R[i] * R[i]; }
            if (k < 30) continue;
            const float db = (float) (10.0 * std::log10 ((eL + 1e-12) / (eR + 1e-12)));
            mn = std::min (mn, db); mx = std::max (mx, db);
        }
        juce::Logger::writeToLog ("SCHWANKEN " + juce::String (wob, 1) + ": Wandern links/rechts " + juce::String (mx - mn, 2) + " dB");
    }

    // ---- Auto-Klang: dunkles Signal messen, Ausgleich muss Hoehen/Mitten anheben
    {
        auto& at = tp->getAutoTone();
        at.clear();
        at.startMeasure (3.0f);
        juce::Random rnd (3);
        juce::AudioBuffer<float> b (2, 256);
        juce::MidiBuffer m;
        float lp = 0.0f;
        for (int k = 0; k < 2000 && at.isMeasuring(); ++k)
        {
            for (int i = 0; i < 256; ++i) { lp += 0.05f * ((rnd.nextFloat() - 0.5f) * 0.6f - lp); b.setSample (0, i, lp); b.setSample (1, i, lp); }
            p->processBlock (b, m);
        }
        juce::Logger::writeToLog ("AUTOTON " + at.toString() + (at.isEnabled() ? " an" : " AUS"));
        at.clear();
    }

    // ---- IR-Pegel: sehr leise und sehr laute Impulsantwort muessen aehnlich laut herauskommen
    {
        for (float amp : { 0.003f, 0.05f, 0.9f })
        {
            const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("test_ir.wav");
            f.deleteFile();
            {
                juce::WavAudioFormat wav;
                std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
                std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), 48000.0, 1, 24, {}, 0));
                if (w != nullptr)
                {
                    os.release();
                    juce::Random r (5);
                    juce::AudioBuffer<float> ir (1, 2048);
                    for (int i = 0; i < 2048; ++i) ir.setSample (0, i, amp * (r.nextFloat() - 0.5f) * std::exp (-(float) i / 300.0f));
                    w->writeFromAudioSampleBuffer (ir, 0, 2048);
                }
            }
            dtm::IrBank bank;
            bank.prepare (48000.0, 256);
            juce::String err;
            bank.loadIR (0, f, err);
            for (int w = 0; w < 30; ++w) { juce::Thread::sleep (50); }
            float real[dtm::IrBank::kNumParams] = {};
            real[dtm::IrBank::pLowCut] = 20.0f; real[dtm::IrBank::pHighCut] = 20000.0f;
            juce::Random rnd (9);
            std::vector<float> in (256), oL (256), oR (256);
            double ein = 0, eout = 0;
            for (int k = 0; k < 120; ++k)
            {
                for (auto& v : in) v = 0.2f * (rnd.nextFloat() - 0.5f);
                bank.process (in.data(), oL.data(), oR.data(), 256, real);
                if (k > 40) for (int i = 0; i < 256; ++i) { ein += in[(size_t) i] * in[(size_t) i]; eout += oL[(size_t) i] * oL[(size_t) i]; }
            }
            juce::Logger::writeToLog ("IRPEGEL Amplitude " + juce::String (amp, 3) + " -> " + juce::String (10.0 * std::log10 (eout / ein + 1e-20), 1) + " dB");
        }
    }

    // ---- Doppel-Spur: Mono-Eingang -> links/rechts muessen verschieden sein, Summe bleibt etwa gleich laut
    {
        tp->globalParam ("dual")->setValueNotifyingHost (0.0f);
        tp->globalParam ("dbl")->setValueNotifyingHost (1.0f);
        juce::AudioBuffer<float> b (2, 256);
        juce::MidiBuffer m;
        juce::Random rnd (11);
        double dsum = 0, ssum = 0;
        for (int k = 0; k < 160; ++k)
        {
            for (int i = 0; i < 256; ++i) { const float v = 0.2f * (rnd.nextFloat() - 0.5f); b.setSample (0, i, v); b.setSample (1, i, v); }
            p->processBlock (b, m);
            if (k > 60) for (int i = 0; i < 256; ++i) { const double d = b.getSample (0, i) - b.getSample (1, i); const double s = b.getSample (0, i) + b.getSample (1, i); dsum += d * d; ssum += s * s; }
        }
        juce::Logger::writeToLog ("DOPPELSPUR Differenz/Summe " + juce::String (10.0 * std::log10 (dsum / (ssum + 1e-12) + 1e-12), 1) + " dB (0 = voll breit)");
        for (float ms : { 0.0f, 100.0f, 12.0f })   // Extremwerte und schnelles Verstellen: nichts darf ausreissen
        {
            auto* t = tp->globalParam ("dbltime");
            t->setValueNotifyingHost (t->convertTo0to1 (ms));
            float peak = 0.0f; bool finite = true;
            for (int k = 0; k < 200; ++k)
            {
                for (int i = 0; i < 256; ++i) { const float v = 0.2f * (rnd.nextFloat() - 0.5f); b.setSample (0, i, v); b.setSample (1, i, v); }
                p->processBlock (b, m);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) { const float y = b.getSample (c, i); finite = finite && std::isfinite (y); peak = std::max (peak, std::abs (y)); }
            }
            juce::Logger::writeToLog ("DOPPELSPUR " + juce::String (ms) + " ms: Spitze " + juce::String (peak, 3) + (finite ? " ok" : " FEHLER"));
        }
        tp->globalParam ("dbl")->setValueNotifyingHost (0.0f);
    }

    {   // Rig-Profil: Rundlauf mit Dateien
        auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("rigtest");
        tmp.deleteRecursively(); tmp.createDirectory();
        auto wav = tmp.getChildFile ("box.wav");
        auto nam = tmp.getChildFile ("amp.nam");
        juce::MemoryBlock blob; for (int i = 0; i < 5000; ++i) blob.append (&i, 4);
        wav.replaceWithData (blob.getData(), blob.getSize());
        nam.replaceWithText ("{\"version\":\"0.5.0\"}");
        juce::ValueTree pre ("DTMPreset");
        juce::ValueTree s0 ("Slot"); s0.setProperty ("namFile", nam.getFullPathName(), nullptr); s0.setProperty ("ir0", wav.getFullPathName(), nullptr); s0.setProperty ("ir1", "/gibt/es/nicht.wav", nullptr);
        pre.appendChild (s0, nullptr);
        juce::String info, err;
        auto rf = tmp.getChildFile ("test.dtmrig");
        const bool ok1 = dtm::RigBundle::save (pre, "RigTest", rf, info);
        wav.deleteFile(); nam.deleteFile();
        juce::ValueTree back;
        const bool ok2 = dtm::RigBundle::load (rf, back, err);
        juce::File w2 (back.getChild (0).getProperty ("ir0").toString());
        juce::MemoryBlock rd; w2.loadFileAsData (rd);
        juce::Logger::writeToLog ("RIG save=" + juce::String ((int) ok1) + " load=" + juce::String ((int) ok2) + " [" + info + "] ir0=" + w2.getFullPathName()
                                  + " gleich=" + juce::String ((int) (rd == blob)) + " nam=" + juce::String ((int) juce::File (back.getChild (0).getProperty ("namFile").toString()).existsAsFile())
                                  + " ir1=" + back.getChild (0).getProperty ("ir1").toString());
        dtm::RigBundle::rigsFolder().getChildFile ("test").deleteRecursively();
    }

    {   // Regler-Set: drei Linear-Modelle mit Verstaerkung 0.25 / 0.5 / 1.0
        auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("settest");
        tmp.deleteRecursively(); tmp.createDirectory();
        std::vector<dtm::NamSetFile::Item> items;
        const float gains[3] = { 0.25f, 0.5f, 1.0f };
        for (int i = 0; i < 3; ++i)
        {
            auto txt = juce::String ("{\"version\":\"0.5.0\",\"architecture\":\"Linear\",\"config\":{\"receptive_field\":1,\"bias\":false},\"weights\":[") + juce::String (gains[i]) + "],\"sample_rate\":48000}";
            dtm::NamSetFile::Item it; it.pos = i * 5.0f; it.name = "Gain" + juce::String (i * 5) + ".nam";
            it.data.append (txt.toRawUTF8(), txt.getNumBytesAsUTF8());
            items.push_back (std::move (it));
        }
        juce::String err;
        auto sf = tmp.getChildFile ("t.dtmset");
        const bool w = dtm::NamSetFile::write (sf, "T", items, err);
        dtm::NamSetBlock blk;
        blk.prepare (48000.0, 512);
        const bool l = blk.loadSet (sf, err);
        juce::String res;
        for (float pos : { 0.0f, 2.5f, 5.0f, 7.5f, 10.0f })
        {
            std::array<float, 16> norm {};
            const auto& inf = dtm::BlockRegistry::get().info (dtm::BlockType::NamSet);
            for (size_t i = 0; i < inf.params.size(); ++i) norm[i] = inf.params[i].toNorm (inf.params[i].def);
            norm[7] = inf.params[7].toNorm (pos);
            dtm::BlockContext ctx;
            float buf[512];
            float last = 0;
            for (int k = 0; k < 40; ++k)
            {
                for (int i = 0; i < 512; ++i) buf[i] = 0.5f;
                blk.update (norm.data(), ctx);
                bool st = false; float R[512] = {};
                blk.process (buf, R, 512, st);
                last = buf[511];
            }
            res += " pos" + juce::String (pos, 1) + "=" + juce::String (last, 3);
        }
        juce::Logger::writeToLog ("REGLERSET w=" + juce::String ((int) w) + " l=" + juce::String ((int) l) + " " + err + res + " | " + blk.getStatusText());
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
