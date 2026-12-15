#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>

namespace dtm
{
class TitanProcessor;

// TONE3000-Browser: Amps, Effekte und IRs suchen, herunterladen (speichern), laden und wieder loeschen.
// Anmeldung ueber die TONE3000-Schnittstelle (Geraete-Code, kein Passwort im Programm).
namespace Tone3000
{
    // currentSlot: gewaehlter Block in der Kette; onLoaded: Oberflaeche nach dem Laden aktualisieren
    void show (TitanProcessor& p, std::function<int()> currentSlot, std::function<void()> onLoaded);
    void close();
    std::unique_ptr<juce::Component> createPanelForTest (TitanProcessor& p);   // nur Bildschirmfoto-Werkzeug   // beim Schliessen des Editors (Fenster haengt an Editor und Prozessor)
}
}
