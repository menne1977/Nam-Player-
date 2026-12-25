#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace dtm
{
// Oberflaechen-Einstellungen (gelten fuer Standalone und Plugin gemeinsam):
// Fenstergroesse, Farben, Startbild. Datei: Dokumente/NAM Player/oberflaeche.xml
namespace UiSettings
{
    juce::PropertiesFile& props();

    // Farben
    struct ColourSlot { const char* key; const char* name; juce::Colour def; };
    const std::vector<ColourSlot>& colourSlots();
    juce::Colour getColour (const juce::String& key);
    void setColour (const juce::String& key, juce::Colour c);
    void resetColours();
    void applyTheme();                 // Theme::* aus den Einstellungen setzen

    // Designs (Farbsaetze). Eingebaute Designs + eigene Dateien (.dtmskin, JSON)
    struct Skin { const char* name; const char* accent; const char* bg; const char* text; const char* laneA; const char* laneB; const char* laneC; };
    const std::vector<Skin>& builtinSkins();
    void applySkin (const Skin& s);
    bool loadSkinFile (const juce::File& f, juce::String& error);   // .dtmskin laden und anwenden
    bool saveSkinFile (const juce::File& f);                        // aktuelle Farben speichern
    // Grafiken (Bilder im Design): beim Start laden, entfernen, Vorlage fuer andere KIs schreiben
    bool loadSkinImages (juce::String* report = nullptr);
    void clearSkinImages();
    juce::File activeSkinFile();
    juce::File writeSkinTemplate (const juce::Image& screenshotOfUi);

    // Ansicht
    double getScale();                 // 1.0 = 1280 x 920
    void setScale (double s);
    // Start-Groesse: 0 = immer 100 % (passt es nicht auf den Bildschirm: so gross wie moeglich),
    // 1 = zuletzt gewaehlte Groesse, 2 = Bildschirm ausfuellen
    int getStartMode();
    void setStartMode (int m);

    // Startbild
    bool getIrVorlauf();
    void setIrVorlauf (bool on);
    bool helpEnabled();            // Hilfetexte beim Ueberfahren mit der Maus
    void setHelpEnabled (bool on);
    bool splashEnabled();
    void setSplashEnabled (bool on);
    juce::File splashImageFile();      // leer = eingebautes Bild
    void setSplashImageFile (const juce::File& f);
}
}
