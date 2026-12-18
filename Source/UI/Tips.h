#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

namespace dtm
{
// Hilfetexte beim Ueberfahren mit der Maus: Schalter ohne eigenen Text bekommen einen aus der Beschriftung.
namespace Tips
{
    inline void set (juce::Component& c, const char* utf8)
    {
        if (auto* t = dynamic_cast<juce::SettableTooltipClient*> (&c))
            if (t->getTooltip().isEmpty()) t->setTooltip (juce::String::fromUTF8 (utf8));
    }

    inline const std::map<juce::String, juce::String>& common()
    {
        static const std::map<juce::String, juce::String> m = []
        {
            std::map<juce::String, juce::String> r;
            auto add = [&r] (const char* k, const char* v) { r[juce::String::fromUTF8 (k)] = juce::String::fromUTF8 (v); };
            add ("<", "Zurück / vorheriger Eintrag");
            add (">", "Weiter / nächster Eintrag");
            add ("X", "Entfernen");
            add ("Schließen", "Dieses Fenster schließen");
            add ("Abbrechen", "Ohne Speichern schließen");
            add ("Speichern", "Speichern");
            add ("Speichern als", "Den aktuellen Klang unter einem neuen Namen als eigenes Preset speichern");
            add ("Stimmgerät", "Stimmgerät öffnen (der Ausgang kann dabei stumm geschaltet werden)");
            add ("Stumm beim Stimmen", "Ausgang stumm schalten, solange das Stimmgerät offen ist");
            add ("Start", "Metronom starten oder anhalten");
            add ("Tap-Tempo", "Im Takt tippen – daraus wird das Tempo berechnet");
            add ("Testton ausgeben", "Spielt einen 1-kHz-Ton mit -18 dBFS auf den Ausgang, um den Ausgangspegel zu prüfen");
            add ("Spitze löschen", "Setzt die Spitzenanzeige zurück");
            add ("Pegel messen", "Startet die Pegelmessung für den Interface-Bezugspegel");
            add ("Program Change wechselt Presets", "Program-Change-Befehle vom Fußcontroller wählen die Presets");
            add ("FCB1010-Standard", "Setzt die MIDI-Zuordnungen auf die Standardbelegung des FCB1010");
            add ("Alle löschen", "Löscht alle MIDI-Zuordnungen");
            add ("Track laden …", "Eine eigene Audiodatei als Backing-Track laden");
            add ("Play", "Abspielen");
            add ("Stop", "Anhalten");
            add ("Schleife", "Track in Schleife wiederholen");
            add ("Laden", "Die eingegebene Adresse laden");
            add ("YouTube", "YouTube öffnen, um zu einem Song mitzuspielen");
            add ("Im Browser", "Die Seite im normalen Web-Browser öffnen");
            add ("Zum Anfang", "Alle Spuren zum Anfang zurückspulen");
            add ("Stumm", "Diese Spur stumm schalten");
            add ("Laden …", "Datei laden");
            add ("Speichern …", "Als Datei speichern");
            add ("Leeren", "Spur löschen");
            add ("● Aufnahme", "Aufnahme dieser Spur starten oder beenden");
            add ("Analysieren", "Vergleicht die gewählten Spuren und berechnet die Platz-Kurven");
            add ("Kurve A → Speicher Spur", "Legt Kurve A im Speicher der gewählten Spur ab (für die Platz-Weiche, Eingang A)");
            add ("Kurve B → Speicher Spur", "Legt Kurve B im Speicher der gewählten Spur ab (für die Platz-Weiche, Eingang B)");
            add ("Profil speichern …", "Die Analyse als Profil-Datei sichern");
            add ("Profil laden …", "Ein gesichertes Profil wieder laden");
            add ("Anmelden", "Bei TONE3000 anmelden (Schlüssel vorher oben eintragen)");
            add ("Abmelden", "Von TONE3000 abmelden");
            add ("Suchen", "TONE3000 mit dem eingegebenen Begriff durchsuchen");
            add ("Laden in … ▾", "Das gewählte Modell in einen Baustein, eine Split-Rack-Spur oder einen IR-Platz laden");
            add ("Modell löschen", "Das gewählte Modell von der Festplatte löschen");
            add ("Ton löschen", "Alle gespeicherten Modelle dieses Tons löschen");
            add ("Ordner zeigen", "Den TONE3000-Ordner auf der Festplatte öffnen");
            add ("A-", "Schrift und Bilder kleiner");
            add ("A+", "Schrift und Bilder größer");
            add ("NAM laden …", "Ein NAM-Modell (.nam) für diese Spur laden");
            add ("Spur an", "Diese Spur ein- oder ausschalten");
            add ("Hörbar", "Ausgang dieser Spur hörbar oder nur im Verbund");
            add ("Phase", "Phase dieser Spur umdrehen");
            add ("IR-Loader an", "Boxen (IR) dieser Spur ein- oder ausschalten");
            add ("Lautheit", "Modell auf gleiche Lautstärke angleichen");
            add ("Pegel aus Modell", "Eingangspegel anhand der im Modell gespeicherten Kalibrierung setzen");
            add ("SPLIT-RACK AN", "Schaltet das Split-Rack (3 NAM-Spuren parallel oder seriell) ein");
            add ("Auto-Pegel", "Summe der Spuren automatisch absenken, damit nichts übersteuert");
            add ("Typ", "Baustein-Typ oder Modell wechseln");
            add ("BLOCK-EDITOR", "Regler des gewählten Bausteins");
            add ("TONE3000", "TONE3000: Amps, Effekte und Boxen suchen, speichern, laden");
            return r;
        }();
        return m;
    }

    // Klick irgendwo im Fenster holt das ganze Fenster nach vorn (damit nie ein Fenster "klebt")
    struct RaiseOnClick : public juce::MouseListener
    {
        explicit RaiseOnClick (juce::Component& c) : owner (c) { owner.addMouseListener (this, true); }
        ~RaiseOnClick() override { owner.removeMouseListener (this); }
        void mouseDown (const juce::MouseEvent&) override
        {
            if (auto* t = owner.getTopLevelComponent())
                if (t->isShowing() && ! t->hasKeyboardFocus (true)) t->toFront (true);
        }
        juce::Component& owner;
    };

    // Alle Schalter unterhalb von c ohne Hilfetext bekommen einen (Zusatzliste "extra" hat Vorrang)
    inline void apply (juce::Component& c, const std::map<juce::String, juce::String>& extra = {})
    {
        for (auto* ch : c.getChildren())
        {
            if (auto* b = dynamic_cast<juce::Button*> (ch))
                if (b->getTooltip().isEmpty())
                {
                    auto text = b->getButtonText();
                    if (text.startsWith ("Box ") && text.endsWith ("laden …")) text = juce::String::fromUTF8 ("Box laden …");
                    auto it = extra.find (text);
                    if (it != extra.end()) b->setTooltip (it->second);
                    else
                    {
                        auto it2 = common().find (text);
                        if (it2 != common().end()) b->setTooltip (it2->second);
                        else if (text == juce::String::fromUTF8 ("Box laden …")) b->setTooltip (juce::String::fromUTF8 ("Eine Box (IR, .wav) in diesen Platz laden"));
                    }
                }
            apply (*ch, extra);
        }
    }
}
}
