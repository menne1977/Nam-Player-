#include "SplitPanel.h"
#include "Tips.h"

#include "FileStep.h"

namespace dtm
{
namespace
{
const ParamSpec* findSpec (const juce::String& id)
{
    for (const auto& d : splitParamDefs())
        if (d.id == id) return &d.spec;
    return nullptr;
}
constexpr int kKnobW = 66, kKnobH = 84;
}

juce::Colour SplitPanel::laneColour (int lane)
{
    return lane <= 0 ? Theme::laneA : lane == 1 ? Theme::laneB : Theme::laneC;
}

float SplitPanel::real (const juce::String& id) const
{
    if (auto* spec = findSpec (id))
        if (auto* p = proc.splitParam (id))
            return spec->toReal (p->getValue());
    return 0.0f;
}

std::unique_ptr<SplitPanel::ToggleCtl> SplitPanel::makeToggle (const juce::String& id, const juce::String& text, juce::Colour accent, bool)
{
    auto t = std::make_unique<ToggleCtl>();
    auto* param = proc.splitParam (id);
    jassert (param != nullptr);
    t->button.setButtonText (text);
    t->button.getProperties().set ("accent", (juce::int64) accent.getARGB());
    auto* btn = &t->button;
    t->attach = std::make_unique<juce::ParameterAttachment> (*param, [this, btn] (float v)
    {
        btn->setToggleState (v >= 0.5f, juce::dontSendNotification);
        repaint();
    });
    auto* att = t->attach.get();
    btn->onClick = [btn, att] { att->setValueAsCompleteGesture (btn->getToggleState() ? 1.0f : 0.0f); };
    att->sendInitialUpdate();
    addAndMakeVisible (t->button);
    return t;
}

ParamControl* SplitPanel::addKnob (juce::OwnedArray<ParamControl>& list, const juce::String& id, juce::Colour accent)
{
    auto* spec = findSpec (id);
    auto* param = proc.splitParam (id);
    jassert (spec != nullptr && param != nullptr);
    auto* c = list.add (new ParamControl (proc, param, *spec, accent, false));
    addAndMakeVisible (c);
    return c;
}

SplitPanel::SplitPanel (TitanProcessor& p) : proc (p), patchBay (p)
{
    addAndMakeVisible (patchBay);
    patchBay.onLoadNam = [this] (int l) { loadNam (l); };
    patchBay.onWiringChanged = [this] { refresh(); };
    templates.setTooltip (juce::String::fromUTF8 ("Fertige Verkabelungen zum Ausprobieren"));
    templates.onClick = [this]
    {
        juce::PopupMenu m;
        const auto names = SplitPatchBay::templateNames();
        for (int i = 0; i < names.size(); ++i) m.addItem (i + 1, names[i]);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&templates), [this] (int r) { if (r > 0) patchBay.applyTemplate (r - 1); });
    };
    addAndMakeVisible (templates);
    latencyLabel.setFont (Fonts::body (12.0f));
    latencyLabel.setColour (juce::Label::textColourId, Theme::textFaint);
    latencyLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (latencyLabel);
    splitOn = makeToggle ("sp_on", "SPLIT-RACK AN", Theme::accent);
    addKnob (topKnobs, "sp_pos", Theme::accent);
    addKnob (topKnobs, "sp_level", Theme::accent);
    addKnob (topKnobs, "sp_mode", Theme::accent);
    addKnob (topKnobs, "sp_blend", Theme::accent);
    autoLevel = makeToggle ("sp_auto", "Auto-Pegel", Theme::accent);
    autoLevel->button.setTooltip (juce::String::fromUTF8 ("Im Parallel-Modus wird die Summe der Spuren automatisch abgesenkt, damit nichts übersteuert."));
    for (int l = 0; l < SplitRack::kLanes; ++l) buildLane (l);
    refresh();
    startTimerHz (10);
}

SplitPanel::~SplitPanel() = default;

void SplitPanel::buildLane (int l)
{
    auto& u = lanes[(size_t) l];
    const auto col = laneColour (l);
    auto id = [l] (const juce::String& key) { return splitLaneId (l, key); };

    u.on = makeToggle (id ("on"), "Spur an", col);
    u.oon = makeToggle (id ("oon"), juce::String::fromUTF8 ("Hörbar"), col);
    u.ophase = makeToggle (id ("ophase"), "Phase", col);
    u.iron = makeToggle (id ("iron"), "IR-Loader an", col);
    u.norm = makeToggle (id ("nam_normalize"), "Lautheit", col);
    u.mlevel = makeToggle (id ("nam_modellevel"), "Pegel aus Modell", col);

    u.namLoad.setButtonText (juce::String::fromUTF8 ("NAM laden …"));
    u.namLoad.onClick = [this, l] { loadNam (l); };
    u.namPrev.setTooltip (juce::String::fromUTF8 ("Vorheriges NAM-Modell aus demselben Ordner"));
    u.namNext.setTooltip (juce::String::fromUTF8 ("Nächstes NAM-Modell aus demselben Ordner"));
    u.namPrev.onClick = [this, l] { stepNam (l, -1); };
    u.namNext.onClick = [this, l] { stepNam (l, 1); };
    u.namClear.setTooltip ("NAM-Modell entfernen");
    u.namClear.onClick = [this, l] { proc.clearSplitNam (l); refresh(); };
    u.namStatus.setJustificationType (juce::Justification::centredLeft);
    u.namStatus.setFont (Fonts::body (13.0f));
    u.namStatus.setColour (juce::Label::textColourId, Theme::textDim);
    u.irStatus.setFont (Fonts::body (12.0f));
    for (auto* c : std::initializer_list<juce::Component*> { &u.namLoad, &u.namClear, &u.namPrev, &u.namNext, &u.namStatus }) addAndMakeVisible (c);

    for (const char* k : { "nam_input", "nam_output", "nam_bass", "nam_mid", "nam_treble" }) addKnob (u.namKnobs, id (k), col);

    addKnob (u.wireKnobs, id ("fi"), col);
    for (int j = 0; j < SplitRack::kLanes; ++j)
        if (j != l) addKnob (u.wireKnobs, id ("f" + juce::String (j)), col);
    addKnob (u.wireKnobs, id ("olvl"), col);
    addKnob (u.wireKnobs, id ("opan"), col);

    for (const char* k : { "ir_oc", "ir_nf", "ir_lowcut", "ir_highcut", "ir_level" }) addKnob (u.irKnobs, id (k), col);

    // Betriebsart des IR-Loaders
    {
        auto* param = proc.splitParam (id ("ir_mode"));
        const auto* spec = findSpec (id ("ir_mode"));
        u.irMode.addItemList (spec->choices, 1);
        u.irMode.getProperties().set ("accent", (juce::int64) col.getARGB());
        u.irModeAttach = std::make_unique<juce::ParameterAttachment> (*param, [this, l, spec, param] (float v)
        {
            lanes[(size_t) l].irMode.setSelectedItemIndex ((int) spec->toReal (param->convertTo0to1 (v)), juce::dontSendNotification);
        });
        auto* att = u.irModeAttach.get();
        auto* combo = &u.irMode;
        combo->onChange = [combo, att, spec] { const int i = combo->getSelectedItemIndex(); if (i >= 0) att->setValueAsCompleteGesture (spec->toNorm ((float) i)); };
        addAndMakeVisible (u.irMode);
        addAndMakeVisible (u.irPad);
        u.irPad.getProperties().set ("accent", (juce::int64) col.getARGB());
        u.irPad.setTooltip (juce::String::fromUTF8 ("Vier-Ecken-Feld: die Boxen dieser Spur mit einem Punkt mischen"));
        u.irPad.onClick = [this, l, col]
        {
            if (! onOpenIrPad) return;
            auto* pr = &proc;
            IrPadOverlay::Target t;
            t.title = juce::String::fromUTF8 ("VIER-ECKEN-FELD  ·  NAM ") + juce::String (l + 1);
            t.colour = col;
            t.folder = proc.getPresets().getUserIRFolder();
            t.bank = [pr, l]() -> IrBank* { return &pr->getSplit().getIr (l); };
            t.param = [pr, l] (int p) { return pr->splitParam (splitLaneId (l, "ir_" + BlockRegistry::get().info (BlockType::IrLoader).params[(size_t) p].key)); };
            t.load = [pr, l] (int box, const juce::File& f, juce::String& err) { return pr->loadSplitIr (l, box, f, err); };
            t.clear = [pr, l] (int box) { pr->clearSplitIr (l, box); };
            onOpenIrPad (std::move (t));
        };
        att->sendInitialUpdate();
    }

    u.irStatus.setColour (juce::Label::textColourId, Theme::textFaint);
    addAndMakeVisible (u.irStatus);

    for (int j = 0; j < IrBank::kSlots; ++j)
    {
        auto& b = u.boxes[(size_t) j];
        b.load.setButtonText (juce::String::fromUTF8 ("Box ") + juce::String (j + 1) + juce::String::fromUTF8 (" laden …"));
        b.load.onClick = [this, l, j] { loadIr (l, j); };
        b.prev.setTooltip (juce::String::fromUTF8 ("Vorherige IR aus demselben Ordner"));
        b.next.setTooltip (juce::String::fromUTF8 ("Nächste IR aus demselben Ordner"));
        b.prev.onClick = [this, l, j] { stepIr (l, j, -1); };
        b.next.onClick = [this, l, j] { stepIr (l, j, 1); };
        b.clear.setTooltip ("Box entfernen");
        b.clear.onClick = [this, l, j] { proc.clearSplitIr (l, j); refresh(); };
        b.name.setFont (Fonts::body (12.5f));
        b.name.setColour (juce::Label::textColourId, Theme::textDim);
        b.name.setJustificationType (juce::Justification::centredLeft);
        for (auto* s : { &b.level, &b.pan })
        {
            s->setSliderStyle (juce::Slider::LinearHorizontal);
            s->setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 20);
            s->getProperties().set ("accent", (juce::int64) col.getARGB());
        }
        auto* lp = proc.splitParam (id ("ir_lvl" + juce::String (j + 1)));
        auto* pp = proc.splitParam (id ("ir_pan" + juce::String (j + 1)));
        b.levelAttach = std::make_unique<juce::SliderParameterAttachment> (*lp, b.level);
        b.panAttach = std::make_unique<juce::SliderParameterAttachment> (*pp, b.pan);
        b.level.setTooltip ("Pegel dieser Box (ganz links = aus)");
        b.pan.setTooltip ("Panorama dieser Box");
        b.level.setDoubleClickReturnValue (true, findSpec (id ("ir_lvl" + juce::String (j + 1)))->toNorm (0.0f));
        b.pan.setDoubleClickReturnValue (true, 0.5);
        for (auto* c : std::initializer_list<juce::Component*> { &b.load, &b.clear, &b.prev, &b.next, &b.name, &b.level, &b.pan }) addAndMakeVisible (c);
    }
}

void SplitPanel::visibilityChanged() { if (isVisible()) refresh(); }

void SplitPanel::refresh()
{
    for (int l = 0; l < SplitRack::kLanes; ++l)
    {
        auto& u = lanes[(size_t) l];
        auto st = proc.getSplit().namStatus (l);
        u.namStatus.setText (st, juce::dontSendNotification);
        u.namStatus.setTooltip (st);
        auto& ir = proc.getSplit().getIr (l);
        for (int j = 0; j < IrBank::kSlots; ++j)
        {
            auto n = ir.getName (j);
            if (ir.isLoaded (j) && ir.getInfo (j).isNotEmpty()) n << "  (" << ir.getInfo (j) << ")";
            u.boxes[(size_t) j].name.setText (n.isEmpty() ? juce::String::fromUTF8 ("— leer —") : n, juce::dontSendNotification);
            u.boxes[(size_t) j].name.setTooltip (n);
        }
        const bool morph = real (splitLaneId (l, "ir_mode")) >= 0.5f;
        u.irStatus.setText (morph ? juce::String::fromUTF8 ("Morph: 1 offen+nah · 2 geschlossen+nah · 3 offen+fern · 4 geschlossen+fern")
                                  : juce::String::fromUTF8 ("Mischer: alle Boxen parallel"), juce::dontSendNotification);
    }
    repaint();
}

void SplitPanel::timerCallback()
{
    if (! isShowing()) return;
    for (int l = 0; l < SplitRack::kLanes; ++l)
    {
        const auto st = proc.getSplit().namStatus (l);
        if (st != lastNamStatus[l]) { lastNamStatus[l] = st; refresh(); return; }
    }
    for (auto* c : topKnobs) c->updateMidiBadge();
    for (auto& u : lanes)
        for (auto* list : { &u.namKnobs, &u.wireKnobs, &u.irKnobs })
            for (auto* c : *list) c->updateMidiBadge();
    // In "Parallel" und "Reihe" bestimmt der Modus die Verdrahtung: die Sende-Regler werden ausgegraut
    const bool free = juce::roundToInt (real ("sp_mode")) == 0;
    for (auto& u : lanes)
        for (int k = 0; k < juce::jmin (3, u.wireKnobs.size()); ++k)
            if (u.wireKnobs[k]->isEnabled() != free) { u.wireKnobs[k]->setEnabled (free); u.wireKnobs[k]->setAlpha (free ? 1.0f : 0.35f); }
    latencyLabel.setText (proc.getSplit().isOn() ? "Laufzeit Split: " + juce::String (1000.0 * proc.getSplit().getLatency() / juce::jmax (1.0, proc.getCurrentSampleRate()), 1) + " ms" : juce::String(), juce::dontSendNotification);
}

void SplitPanel::loadNam (int lane)
{
    chooser = std::make_unique<juce::FileChooser> (juce::String::fromUTF8 ("NAM-Modell für Spur ") + splitLaneName (lane) + juce::String::fromUTF8 (" laden"),
                                                   proc.getPresets().getUserNamFolder(), "*.nam");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, lane] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (f == juce::File()) return;
        juce::String err;
        if (! proc.loadSplitNam (lane, f, err))
            lanes[(size_t) lane].namStatus.setText ("Fehler: " + err, juce::dontSendNotification);
        else
            refresh();
    });
}

void SplitPanel::stepNam (int lane, int dir)
{
    juce::File cur;
    if (auto* nb = proc.getSplit().getNam (lane)) cur = nb->getModelFile();
    const auto f = stepFile (cur, proc.getPresets().getUserNamFolder(), "*.nam", dir);
    if (f == juce::File()) { lanes[(size_t) lane].namStatus.setText (juce::String::fromUTF8 ("Keine NAM-Dateien im Ordner"), juce::dontSendNotification); return; }
    juce::String err;
    if (! proc.loadSplitNam (lane, f, err)) lanes[(size_t) lane].namStatus.setText ("Fehler: " + err, juce::dontSendNotification);
    else refresh();
}

void SplitPanel::stepIr (int lane, int slot, int dir)
{
    const auto cur = proc.getSplit().getIr (lane).getFile (slot);
    const auto f = stepFile (cur, proc.getPresets().getUserIRFolder(), IrBank::filePatterns (true), dir);
    if (f == juce::File()) { lanes[(size_t) lane].irStatus.setText (juce::String::fromUTF8 ("Keine IR-Dateien im Ordner"), juce::dontSendNotification); return; }
    juce::String err;
    if (! proc.loadSplitIr (lane, slot, f, err)) { lanes[(size_t) lane].irStatus.setText ("Fehler: " + err, juce::dontSendNotification); return; }
    const auto id = splitLaneId (lane, "ir_lvl" + juce::String (slot + 1));
    if (auto* p = proc.splitParam (id))
        if (real (id) <= -59.5f) p->setValueNotifyingHost (findSpec (id)->toNorm (0.0f));
    refresh();
}

void SplitPanel::loadIr (int lane, int slot)
{
    chooser = std::make_unique<juce::FileChooser> (juce::String::fromUTF8 ("Impulsantwort für Spur ") + splitLaneName (lane) + ", Box " + juce::String (slot + 1),
                                                   proc.getPresets().getUserIRFolder(), IrBank::filePatterns());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, lane, slot] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (f == juce::File()) return;
        juce::String err;
        if (! proc.loadSplitIr (lane, slot, f, err))
            lanes[(size_t) lane].irStatus.setText ("Fehler: " + err, juce::dontSendNotification);
        else
        {
            // eine geladene Box soll auch zu hoeren sein: Pegel aus -> 0 dB
            if (auto* p = proc.splitParam (splitLaneId (lane, "ir_lvl" + juce::String (slot + 1))))
                if (real (splitLaneId (lane, "ir_lvl" + juce::String (slot + 1))) <= -59.5f)
                    p->setValueNotifyingHost (findSpec (splitLaneId (lane, "ir_lvl" + juce::String (slot + 1)))->toNorm (0.0f));
            refresh();
        }
    });
}

// ------------------------------------------------------------------ Layout
void SplitPanel::resized()
{
    auto r = getLocalBounds().reduced (14, 6);
    topArea = r.removeFromTop (78);
    {
        auto t = topArea;
        splitOn->button.setBounds (t.removeFromLeft (170).withSizeKeepingCentre (160, 30));
        topKnobs[0]->setBounds (t.removeFromLeft (kKnobW + 8).withHeight (kKnobH - 6));
        topKnobs[1]->setBounds (t.removeFromLeft (kKnobW + 8).withHeight (kKnobH - 6));
        topKnobs[2]->setBounds (t.removeFromLeft (150).withHeight (kKnobH - 6));     // Modus
        topKnobs[3]->setBounds (t.removeFromLeft (kKnobW + 8).withHeight (kKnobH - 6)); // Blend A/B
        autoLevel->button.setBounds (t.removeFromLeft (110).withSizeKeepingCentre (104, 26));
        t.removeFromLeft (12);
        templates.setBounds (t.removeFromLeft (150).withSizeKeepingCentre (150, 30));
        latencyLabel.setBounds (t.reduced (8, 20));
    }
    r.removeFromTop (6);
    patchBay.setBounds (r.removeFromTop (236));
    r.removeFromTop (8);

    const int gap = 10;
    const int colW = (r.getWidth() - 2 * gap) / SplitRack::kLanes;
    for (int l = 0; l < SplitRack::kLanes; ++l)
    {
        auto& u = lanes[(size_t) l];
        u.area = juce::Rectangle<int> (r.getX() + l * (colW + gap), r.getY(), colW, r.getHeight());
        auto a = u.area;

        u.header = a.removeFromTop (30);
        {
            auto h = u.header.reduced (8, 3);
            h.removeFromLeft (76);   // Titel
            u.on->button.setBounds (h.removeFromLeft (100));
            u.oon->button.setBounds (h.removeFromLeft (96));
            u.ophase->button.setBounds (h.removeFromLeft (92));
        }
        a.removeFromTop (4);

        // NAM-Karte
        u.cardNam = a.removeFromTop (30 + kKnobH + 12 + 26);
        {
            auto c = u.cardNam.reduced (8, 5);
            auto row = c.removeFromTop (26);
            u.namLoad.setBounds (row.removeFromLeft (112));
            row.removeFromLeft (3);
            u.namPrev.setBounds (row.removeFromLeft (26));
            u.namNext.setBounds (row.removeFromLeft (26));
            row.removeFromLeft (3);
            u.namClear.setBounds (row.removeFromLeft (26));
            row.removeFromLeft (8);
            u.namStatus.setBounds (row);
            c.removeFromTop (4);
            auto kr = c.removeFromTop (kKnobH);
            for (auto* k : u.namKnobs) k->setBounds (kr.removeFromLeft (kKnobW));
            auto tr = c.removeFromTop (26);
            u.norm->button.setBounds (tr.removeFromLeft (130).reduced (0, 1));
            u.mlevel->button.setBounds (tr.removeFromLeft (190).reduced (0, 1));
        }
        a.removeFromTop (4);

        // Verdrahtung + Mixer
        u.cardWire = a.removeFromTop (18 + kKnobH + 6);
        {
            auto c = u.cardWire.reduced (8, 3);
            c.removeFromTop (16);
            for (auto* k : u.wireKnobs) k->setBounds (c.removeFromLeft (kKnobW));
        }
        a.removeFromTop (4);

        // IR-Loader (feste Hoehe, damit alle 4 Boxen ganz zu sehen sind)
        u.cardIr = a.removeFromTop (8 + 16 + 26 + kKnobH + 2 + IrBank::kSlots * 50 + 10);
        {
            auto c = u.cardIr.reduced (8, 5);
            c.removeFromTop (16);
            auto row = c.removeFromTop (26);
            u.iron->button.setBounds (row.removeFromLeft (112));
            row.removeFromLeft (6);
            u.irPad.setBounds (row.removeFromRight (84).reduced (0, 1));
            row.removeFromRight (6);
            u.irMode.setBounds (row.reduced (0, 1));
            auto kr = c.removeFromTop (kKnobH);
            for (auto* k : u.irKnobs) k->setBounds (kr.removeFromLeft (kKnobW));
            auto note = kr;
            note.removeFromLeft (4);
            u.irStatus.setBounds (note);
            c.removeFromTop (2);
            for (auto& b : u.boxes)
            {
                // Zeile 1: Laden, < >, Dateiname, X   ·   Zeile 2: Pegel und Panorama
                auto br = c.removeFromTop (26);
                b.load.setBounds (br.removeFromLeft (100).reduced (0, 2));
                b.prev.setBounds (br.removeFromLeft (24).reduced (0, 2));
                b.next.setBounds (br.removeFromLeft (24).reduced (0, 2));
                br.removeFromLeft (6);
                b.clear.setBounds (br.removeFromRight (26).reduced (0, 2));
                b.name.setBounds (br);
                auto sr = c.removeFromTop (24);
                sr.removeFromLeft (14);
                b.level.setBounds (sr.removeFromLeft (sr.getWidth() / 2).reduced (0, 1));
                b.pan.setBounds (sr.reduced (0, 1));
            }
        }
    }
}

// ------------------------------------------------------------------ Zeichnen
void SplitPanel::paint (juce::Graphics& g)
{
    using namespace juce;
    if (drawSkinArea (g, *this, SkinImages::panel)) g.fillAll (Theme::bg.withAlpha (SkinImages::panelOpacity));
    else g.fillAll (Theme::bg);

    // Titel links oben
    g.setColour (Theme::textDim);
    g.setFont (Fonts::label (12.0f));

    for (int l = 0; l < SplitRack::kLanes; ++l)
    {
        auto& u = lanes[(size_t) l];
        const auto col = laneColour (l);
        const bool laneOn = real (splitLaneId (l, "on")) >= 0.5f;
        auto card = [&] (Rectangle<int> a, const String& caption)
        {
            auto f = a.toFloat().reduced (1.0f);
            g.setColour (Theme::panel);
            g.fillRoundedRectangle (f, 8.0f);
            g.setColour (Theme::line);
            g.drawRoundedRectangle (f, 8.0f, 1.0f);
            g.setColour (col.withAlpha (laneOn ? 0.9f : 0.35f));
            g.fillRoundedRectangle (f.withWidth (4.0f).reduced (0, 6), 2.0f);
            if (caption.isNotEmpty())
            {
                g.setColour (Theme::textFaint);
                g.setFont (Fonts::label (12.0f));
                g.drawText (caption, a.reduced (14, 3).removeFromTop (14), Justification::centredLeft);
            }
        };
        // Kopfzeile
        {
            auto f = u.header.toFloat().reduced (1.0f);
            g.setColour (col.withAlpha (laneOn ? 0.18f : 0.07f));
            g.fillRoundedRectangle (f, 8.0f);
            g.setColour (laneOn ? col : Theme::textFaint);
            g.setFont (Fonts::title (22.0f));
            g.drawText ("NAM " + juce::String (l + 1), u.header.reduced (12, 0).withWidth (84), Justification::centredLeft);
        }
        card (u.cardNam, "");
        card (u.cardWire, juce::String::fromUTF8 ("VERDRAHTUNG  ·  MIXER"));
        card (u.cardIr, juce::String::fromUTF8 ("IR-LOADER  ·  BIS ZU 4 BOXEN"));
    }
}
} // namespace dtm
