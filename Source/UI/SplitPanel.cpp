#include "SplitPanel.h"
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
    static const juce::Colour c[] = { juce::Colour (0xffff8a3d), juce::Colour (0xff4c9bef), juce::Colour (0xff5ccf72) };
    return c[juce::jlimit (0, 2, lane)];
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

SplitPanel::SplitPanel (TitanProcessor& p) : proc (p)
{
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
    u.mlevel = makeToggle (id ("nam_modellevel"), "Pegel a. Modell", col);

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
                                  : juce::String::fromUTF8 ("Mischer: alle geladenen Boxen laufen parallel"), juce::dontSendNotification);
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
    const bool free = mode() == 0;
    for (auto& u : lanes)
        for (int k = 0; k < juce::jmin (3, u.wireKnobs.size()); ++k)
            if (u.wireKnobs[k]->isEnabled() != free) { u.wireKnobs[k]->setEnabled (free); u.wireKnobs[k]->setAlpha (free ? 1.0f : 0.35f); }
    repaint (schematicArea);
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
    const auto f = stepFile (cur, proc.getPresets().getUserIRFolder(), "*.wav;*.aif;*.aiff", dir);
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
                                                   proc.getPresets().getUserIRFolder(), "*.wav;*.aif;*.aiff");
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
        schematicArea = t.reduced (12, 0);
    }
    r.removeFromTop (6);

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
            h.removeFromLeft (84);   // Titel
            u.on->button.setBounds (h.removeFromLeft (92));
            u.oon->button.setBounds (h.removeFromLeft (84));
            u.ophase->button.setBounds (h.removeFromLeft (76));
        }
        a.removeFromTop (4);

        // NAM-Karte
        u.cardNam = a.removeFromTop (30 + kKnobH + 12);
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
            kr.removeFromLeft (4);
            u.norm->button.setBounds (kr.removeFromTop (28).reduced (0, 2));
            u.mlevel->button.setBounds (kr.removeFromTop (28).reduced (0, 2));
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

        // IR-Loader
        u.cardIr = a;
        {
            auto c = u.cardIr.reduced (8, 5);
            auto row = c.removeFromTop (26);
            u.iron->button.setBounds (row.removeFromLeft (112));
            row.removeFromLeft (6);
            u.irMode.setBounds (row.reduced (0, 1));
            auto kr = c.removeFromTop (kKnobH);
            for (auto* k : u.irKnobs) k->setBounds (kr.removeFromLeft (kKnobW));
            auto note = kr;
            note.removeFromLeft (4);
            u.irStatus.setBounds (note);
            c.removeFromTop (2);
            for (auto& b : u.boxes)
            {
                auto br = c.removeFromTop (28);
                b.load.setBounds (br.removeFromLeft (100).reduced (0, 2));
                b.prev.setBounds (br.removeFromLeft (24).reduced (0, 2));
                b.next.setBounds (br.removeFromLeft (24).reduced (0, 2));
                br.removeFromLeft (4);
                b.clear.setBounds (br.removeFromRight (26).reduced (0, 2));
                b.pan.setBounds (br.removeFromRight (112));
                b.level.setBounds (br.removeFromRight (128));
                b.name.setBounds (br);
            }
        }
    }
}

// ------------------------------------------------------------------ Zeichnen
int SplitPanel::mode() const { return juce::jlimit (0, 2, juce::roundToInt (real ("sp_mode"))); }

float SplitPanel::effFromIn (int l) const
{
    const bool on = real (splitLaneId (l, "on")) >= 0.5f;
    if (mode() == 1) return on ? 100.0f : 0.0f;
    if (mode() == 2)
    {
        for (int k = 0; k < l; ++k) if (real (splitLaneId (k, "on")) >= 0.5f) return 0.0f;
        if (on) return 100.0f;
        for (int k = 0; k < SplitRack::kLanes; ++k) if (real (splitLaneId (k, "on")) >= 0.5f) return 0.0f;
        return l == 0 ? 100.0f : 0.0f;
    }
    return real (splitLaneId (l, "fi"));
}

float SplitPanel::effSend (int l, int j) const
{
    if (mode() == 1) return 0.0f;
    if (mode() == 2)
    {
        if (j >= l || real (splitLaneId (l, "on")) < 0.5f || real (splitLaneId (j, "on")) < 0.5f) return 0.0f;
        for (int k = j + 1; k < l; ++k) if (real (splitLaneId (k, "on")) >= 0.5f) return 0.0f;
        return 100.0f;
    }
    return real (splitLaneId (l, "f" + juce::String (j)));
}

bool SplitPanel::effAudible (int l) const
{
    const bool on = real (splitLaneId (l, "on")) >= 0.5f;
    if (mode() == 2)
    {
        int last = -1;
        for (int k = 0; k < SplitRack::kLanes; ++k) if (real (splitLaneId (k, "on")) >= 0.5f) last = k;
        return l == (last < 0 ? 0 : last);
    }
    bool a = real (splitLaneId (l, "oon")) >= 0.5f && real (splitLaneId (l, "olvl")) > -59.5f;
    if (mode() == 1) a = a && on;
    const float b = real ("sp_blend");
    if (mode() != 2 && ((l == 0 && b >= 99.5f) || (l == 1 && b <= -99.5f))) a = false;
    return a;
}

void SplitPanel::drawSchematic (juce::Graphics& g, juce::Rectangle<float> r)
{
    using namespace juce;
    g.setColour (Theme::bgDeep);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (Theme::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    const bool on = real ("sp_on") >= 0.5f;
    const float cy = r.getCentreY() - 6.0f;
    const Point<float> in (r.getX() + 26.0f, cy), out (r.getRight() - 26.0f, cy);
    const float bw = 110.0f, bh = 28.0f;
    Rectangle<float> box[3];
    for (int l = 0; l < 3; ++l)
        box[l] = Rectangle<float> (bw, bh).withCentre ({ r.getX() + r.getWidth() * (0.25f + 0.25f * l), cy });

    auto alphaOf = [on] (float percent) { return on ? jlimit (0.0f, 1.0f, percent / 100.0f) * 0.85f + (percent > 0.5f ? 0.15f : 0.0f) : 0.12f; };
    auto line = [&g] (Point<float> a, Point<float> b, float curveY, Colour c, float alpha, float thickness)
    {
        Path p;
        p.startNewSubPath (a);
        p.quadraticTo ((a.x + b.x) * 0.5f, curveY, b.x, b.y);
        g.setColour (c.withAlpha (alpha));
        g.strokePath (p, PathStrokeType (thickness));
        const float ang = std::atan2 (b.y - curveY, b.x - (a.x + b.x) * 0.5f);
        Path ah;
        ah.addTriangle (0, -4, 0, 4, 8, 0);
        g.fillPath (ah, AffineTransform::rotation (ang).translated (b.x, b.y));
    };

    // Eingang
    g.setColour (Theme::textDim);
    g.fillEllipse (Rectangle<float> (14, 14).withCentre (in));
    g.setFont (Fonts::label (12.0f));
    g.drawText ("IN", Rectangle<float> (in.x - 20, in.y + 8, 40, 14), Justification::centred);
    g.drawText ("OUT", Rectangle<float> (out.x - 20, out.y + 8, 40, 14), Justification::centred);
    g.fillEllipse (Rectangle<float> (14, 14).withCentre (out));

    for (int l = 0; l < 3; ++l)
    {
        const auto col = laneColour (l);
        const float fi = effFromIn (l);
        line (in.translated (7, 0), { box[l].getX() - 1, box[l].getCentreY() }, l == 0 ? cy : (l == 1 ? cy - 26.0f : cy + 30.0f + 0.0f), col, alphaOf (fi), 2.0f + fi * 0.02f);
        // Spur -> OUT
        const bool oon = effAudible (l);
        line ({ box[l].getRight() + 1, box[l].getCentreY() }, out.translated (-7, 0), l == 0 ? cy : (l == 1 ? cy + 26.0f : cy - 30.0f), col, oon ? (on ? 0.9f : 0.2f) : 0.08f, 2.0f);
        // Spur j -> Spur l
        for (int j = 0; j < 3; ++j)
        {
            if (j == l) continue;
            const float f = effSend (l, j);
            if (f < 0.5f) continue;
            const bool fwd = j < l;
            const float curve = fwd ? box[l].getY() - 22.0f : box[l].getBottom() + 22.0f;
            Point<float> a (fwd ? box[j].getRight() : box[j].getX(), box[j].getCentreY());
            Point<float> b (fwd ? box[l].getX() : box[l].getRight(), box[l].getCentreY());
            line (a, b, (a.y + curve) * 0.5f + (fwd ? -14.0f : 14.0f), laneColour (j), alphaOf (f), 1.8f);
        }
    }
    for (int l = 0; l < 3; ++l)
    {
        const bool laneOn = real (splitLaneId (l, "on")) >= 0.5f;
        g.setColour (Theme::panelHi);
        g.fillRoundedRectangle (box[l], 6.0f);
        g.setColour (laneColour (l).withAlpha (laneOn && on ? 1.0f : 0.35f));
        g.drawRoundedRectangle (box[l], 6.0f, 1.6f);
        // Pegelanzeige unter dem Kasten
        const float lv = jlimit (0.0f, 1.0f, proc.getSplit().getLaneLevel (l) * 1.2f);
        g.fillRoundedRectangle (Rectangle<float> (box[l].getX() + 6, box[l].getBottom() - 5, (box[l].getWidth() - 12) * lv, 2.5f), 1.2f);
        g.setColour (Theme::text);
        g.setFont (Fonts::label (14.0f));
        String t = "SPUR " + splitLaneName (l);
        if (auto* nb = proc.getSplit().getNam (l)) { t << "  ·  " << nb->getModelInfo().upToFirstOccurrenceOf ("  |", false, false).substring (0, 12); }
        g.drawText (t, box[l].reduced (4, 0).withTrimmedBottom (4), Justification::centred, true);
    }
    g.setColour (Theme::textFaint);
    g.setFont (Fonts::body (11.5f));
    const String hintText = mode() == 1 ? String::fromUTF8 ("PARALLEL: alle eingeschalteten Spuren vom Eingang, Blend mischt A und B.  Laufzeiten werden ausgeglichen.")
                          : mode() == 2 ? String::fromUTF8 ("REIHE: A → B → C (nur eingeschaltete Spuren), zu hören ist die letzte Spur mit ihrem Mixer.")
                          : String::fromUTF8 ("FREI: Reihe = B \"von Spur A\" 100 %, \"von Eingang\" 0 %.  Parallel = alle \"von Eingang\".  Schleifen werden aufgebrochen.");
    g.drawFittedText (hintText,
                      r.reduced (10, 2).removeFromBottom (14).toNearestInt(), Justification::centred, 1, 0.7f);
}

void SplitPanel::paint (juce::Graphics& g)
{
    using namespace juce;
    g.fillAll (Theme::bg);
    drawSchematic (g, schematicArea.toFloat());

    // Titel links oben
    g.setColour (Theme::textDim);
    g.setFont (Fonts::label (12.0f));
    g.drawText ("POSITION IN DER KETTE: PLÄTZE DAVOR", topArea.removeFromBottom (14).withTrimmedLeft (170).withWidth (170), Justification::centredLeft);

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
            g.drawText ("SPUR " + splitLaneName (l), u.header.reduced (12, 0).withWidth (84), Justification::centredLeft);
        }
        card (u.cardNam, "");
        card (u.cardWire, juce::String::fromUTF8 ("VERDRAHTUNG  ·  MIXER"));
        card (u.cardIr, juce::String::fromUTF8 ("IR-LOADER  ·  BIS ZU 4 BOXEN"));
    }
}
} // namespace dtm
