#include "BlockEditor.h"
#include "Tips.h"

#include "ChainView.h"
#include "FileStep.h"
#include "PluginManagerWindow.h"
#include "../DSP/MatchEqBlock.h"
#include "../DSP/IrBank.h"
#include "../DSP/DriveBlocks.h"
#include "../DSP/UtilityBlocks.h"
#include "../DSP/NamBlock.h"
#include "../DSP/NamSetBlock.h"
#include "../DSP/PluginHostBlock.h"
#include "../DSP/CustomBlock.h"
#include "../DSP/AirwindowsBlock.h"
#include "../DSP/PedalBlocks.h"
#include "../DSP/StudioBlocks.h"
#include "../DSP/SpecialBlocks.h"

namespace dtm
{
// ================================================================== ParamControl
ParamControl::ParamControl (TitanProcessor& p, juce::RangedAudioParameter* prm, const ParamSpec& s, juce::Colour acc, bool lg)
    : proc (p), param (prm), spec (s), accent (acc), large (lg)
{
    using namespace juce;
    if (spec.type == PType::Float)
    {
        knob.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        knob.setRotaryParameters (MathConstants<float>::pi * 1.22f, MathConstants<float>::pi * 2.78f, true);
        knob.getProperties().set ("accent", (juce::int64) accent.getARGB());
        knob.getProperties().set ("bipolar", spec.min < 0 && spec.max > 0 && std::abs (spec.min + spec.max) < 1e-3f);
        knob.setMouseDragSensitivity (220);
        knob.setVelocityBasedMode (false);
        knob.setScrollWheelEnabled (true);
        sliderAttach = std::make_unique<SliderParameterAttachment> (*param, knob);
        // nach dem Attachment setzen: es ersetzt sonst die Anzeige durch den Parametertext
        // (wichtig fuer eigene Effekte, deren Bereiche aus der .dtmeff-Datei kommen)
        knob.textFromValueFunction = [this] (double v) { return spec.format (spec.toReal ((float) v)); };
        knob.setDoubleClickReturnValue (true, spec.toNorm (spec.def));
        knob.onValueChange = [this] { updateValueText(); };
        knob.onRightClick = [this] { showMidiMenu(); };
        knob.setTooltip (spec.name + juce::String::fromUTF8 ("  –  Doppelklick: Standard, Rechtsklick: MIDI-Learn"));
        addAndMakeVisible (knob);
    }
    else if (spec.type == PType::Choice)
    {
        combo.addItemList (spec.choices, 1);
        combo.getProperties().set ("accent", (juce::int64) accent.getARGB());
        attach = std::make_unique<ParameterAttachment> (*param, [this] (float v)
        {
            combo.setSelectedItemIndex ((int) spec.toReal (param->convertTo0to1 (v)), dontSendNotification);
        });
        combo.onChange = [this]
        {
            const int i = combo.getSelectedItemIndex();
            if (i >= 0) attach->setValueAsCompleteGesture (spec.toNorm ((float) i));
        };
        addAndMakeVisible (combo);
        attach->sendInitialUpdate();
    }
    else
    {
        toggle.getProperties().set ("accent", (juce::int64) accent.getARGB());
        attach = std::make_unique<ParameterAttachment> (*param, [this] (float v)
        {
            toggle.setToggleState (param->convertTo0to1 (v) >= 0.5f, dontSendNotification);
            repaint();
        });
        toggle.onClick = [this] { attach->setValueAsCompleteGesture (toggle.getToggleState() ? 1.0f : 0.0f); };
        addAndMakeVisible (toggle);
        attach->sendInitialUpdate();
    }
    updateValueText();
    updateMidiBadge();
}

ParamControl::~ParamControl() = default;

void ParamControl::updateValueText()
{
    if (spec.type == PType::Float) valueText = knob.getTextFromValue (knob.getValue());
    repaint();
}

void ParamControl::updateMidiBadge()
{
    const int cc = proc.getMidi().getCCForParam (param->getParameterIndex());
    if (cc != midiCC) { midiCC = cc; repaint(); }
}

void ParamControl::resized()
{
    auto r = getLocalBounds();
    if (spec.type == PType::Float)
    {
        r.removeFromTop (20);
        r.removeFromBottom (22);
        const int s = juce::jmin (r.getWidth(), r.getHeight());
        knob.setBounds (r.withSizeKeepingCentre (s, s));
    }
    else if (spec.type == PType::Choice)
    {
        r.removeFromTop (22);
        combo.setBounds (r.removeFromTop (30).reduced (4, 0));
    }
    else
    {
        r.removeFromTop (22);
        toggle.setBounds (r.removeFromTop (30).withSizeKeepingCentre (50, 26));
    }
}

void ParamControl::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds();
    g.setColour (Theme::textDim);
    g.setFont (Fonts::label (large ? 15.0f : 14.0f));
    g.drawFittedText (spec.name.toUpperCase(), r.removeFromTop (20).reduced (2, 0), Justification::centred, 1, 0.8f);
    if (spec.type == PType::Float)
    {
        auto vr = getLocalBounds().removeFromBottom (22).reduced (8, 1);
        g.setColour (Theme::panelLo);
        g.fillRoundedRectangle (vr.toFloat(), 4.0f);
        g.setColour (knob.isMouseOverOrDragging() ? accent : Theme::text);
        g.setFont (Fonts::bodyBold (13.5f));
        g.drawFittedText (valueText, vr, Justification::centred, 1, 0.8f);
    }
    if (midiCC >= 0)
    {
        auto b = Rectangle<float> ((float) getWidth() - 30, 18, 28, 13);
        g.setColour (Theme::accent.withAlpha (0.85f));
        g.fillRoundedRectangle (b, 3.0f);
        g.setColour (Colours::black);
        g.setFont (Fonts::label (11.0f));
        g.drawText ("CC" + String (midiCC), b, Justification::centred);
    }
    if (proc.getMidi().getLearnParam() == param->getParameterIndex())
    {
        g.setColour (Theme::accent);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 6.0f, 1.5f);
    }
}

void ParamControl::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) showMidiMenu();
}

void ParamControl::showMidiMenu()
{
    juce::PopupMenu m;
    const int idx = param->getParameterIndex();
    m.addSectionHeader (spec.name);
    m.addItem (1, juce::String::fromUTF8 ("MIDI-Learn (nächsten CC bewegen)"));
    if (midiCC >= 0) m.addItem (2, "MIDI-Zuordnung entfernen (CC " + juce::String (midiCC) + ")");
    m.addSeparator();
    m.addItem (3, "Standardwert");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, idx] (int r)
    {
        if (r == 1) { proc.getMidi().startLearn (idx); repaint(); }
        else if (r == 2) { proc.getMidi().clearParam (idx); updateMidiBadge(); }
        else if (r == 3) param->setValueNotifyingHost (spec.toNorm (spec.def));
    });
}

// ================================================================== GraphPanel
bool GraphPanel::hasGraph (BlockType t)
{
    return t == BlockType::MatchEQ || t == BlockType::ParamEQ || t == BlockType::GraphicEQ
        || t == BlockType::Pickup || t == BlockType::Drive || t == BlockType::PedalLab || t == BlockType::MetalZone || t == BlockType::Acoustic;
}

void GraphPanel::drawCurve (juce::Graphics& g, juce::Rectangle<float> a, const std::vector<float>& f, const std::vector<float>& db, float range, juce::Colour c)
{
    using namespace juce;
    if (f.empty()) return;
    auto xOf = [&] (float fr) { return a.getX() + a.getWidth() * (std::log (fr / 20.0f) / std::log (1000.0f)); };
    auto yOf = [&] (float d) { return a.getCentreY() - a.getHeight() * 0.5f * jlimit (-1.2f, 1.2f, d / range); };
    Path p, fill;
    for (size_t i = 0; i < f.size(); ++i)
    {
        const float x = xOf (f[i]), y = yOf (db[i]);
        if (i == 0) { p.startNewSubPath (x, y); fill.startNewSubPath (x, a.getBottom()); fill.lineTo (x, y); }
        else { p.lineTo (x, y); fill.lineTo (x, y); }
    }
    fill.lineTo (xOf (f.back()), a.getBottom());
    fill.closeSubPath();
    g.setGradientFill (ColourGradient (c.withAlpha (0.28f), 0, a.getY(), c.withAlpha (0.02f), 0, a.getBottom(), false));
    g.fillPath (fill);
    g.setColour (c);
    g.strokePath (p, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
}

void GraphPanel::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    g.setColour (Theme::bgDeep);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (Theme::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
    const auto t = proc.getSlotType (slot);
    auto* b = proc.getSlotBlock (slot);
    if (b == nullptr) return;
    const auto col = BlockRegistry::categoryColour (BlockRegistry::get().info (t).category);
    auto a = r.reduced (14.0f, 18.0f).withTrimmedTop (8);
    g.setFont (Fonts::label (13.0f));

    auto drawGrid = [&] (float range)
    {
        const float freqs[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
        for (auto f : freqs)
        {
            const float x = a.getX() + a.getWidth() * (std::log (f / 20.0f) / std::log (1000.0f));
            g.setColour (Colours::white.withAlpha (0.05f));
            g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
            g.setColour (Theme::textFaint);
            g.drawText (f >= 1000 ? String ((int) (f / 1000)) + "k" : String ((int) f), Rectangle<float> (x - 20, a.getBottom() + 2, 40, 14), Justification::centred);
        }
        for (int d = -2; d <= 2; ++d)
        {
            const float y = a.getCentreY() - a.getHeight() * 0.25f * d;
            g.setColour (Colours::white.withAlpha (d == 0 ? 0.12f : 0.05f));
            g.drawHorizontalLine ((int) y, a.getX(), a.getRight());
            g.setColour (Theme::textFaint);
            g.drawText (String ((int) (range * 0.5f * d)), Rectangle<float> (r.getX() + 2, y - 7, 22, 14), Justification::centredLeft);
        }
    };

    std::vector<float> f, db;
    String title;
    float range = 24;
    if (t == BlockType::MatchEQ)
    {
        title = "ABGLEICH-KURVE";
        static_cast<MatchEQBlock*> (b)->getResponse (f, db);
        range = 18;
    }
    else if (t == BlockType::ParamEQ)
    {
        title = "EQ";
        auto* e = static_cast<ParamEQBlock*> (b);
        for (float fr = 20; fr <= 20000; fr *= 1.04f) { f.push_back (fr); db.push_back ((float) e->responseDb (fr)); }
    }
    else if (t == BlockType::GraphicEQ)
    {
        title = "EQ";
        auto* e = static_cast<GraphicEQBlock*> (b);
        for (float fr = 20; fr <= 20000; fr *= 1.04f) { f.push_back (fr); db.push_back ((float) e->responseDb (fr)); }
    }
    else if (t == BlockType::Pickup)
    {
        auto* pu = static_cast<PickupBlock*> (b);
        title = "UNTERSCHIED ZUM STANDARD-AUFBAU  |  RESONANZ " + String (pu->getResonance() / 1000.0, 2) + " kHz";
        for (float fr = 20; fr <= 20000; fr *= 1.04f) { f.push_back (fr); db.push_back ((float) pu->responseDb (fr)); }
    }
    else if (t == BlockType::MetalZone)
    {
        title = "EQ (NACH DEN DIODEN)";
        auto* e = static_cast<MetalZoneBlock*> (b);
        for (float fr = 20; fr <= 20000; fr *= 1.04f) { f.push_back (fr); db.push_back ((float) e->responseDb (fr)); }
        range = 36;
    }
    else if (t == BlockType::Acoustic)
    {
        title = "KORPUS-FREQUENZGANG";
        auto* e = static_cast<AcousticBlock*> (b);
        for (float fr = 20; fr <= 20000; fr *= 1.04f) { f.push_back (fr); db.push_back ((float) e->responseDb (fr)); }
    }
    else if (t == BlockType::Drive || t == BlockType::PedalLab)
    {
        // Clipping-Kennlinie der gewaehlten Dioden
        g.setColour (Theme::textDim);
        g.drawText ("CLIPPING-KENNLINIE (DIODEN)", r.reduced (14, 6).removeFromTop (14), Justification::topLeft);
        const auto& info = BlockRegistry::get().info (t);
        auto val = [&] (const char* k) { const int i = info.indexOf (k); return info.params[(size_t) i].toReal (proc.getSlotParam (slot, i)->getValue()); };
        DiodePair d;
        int clip;
        double rs;
        if (t == BlockType::PedalLab)
        {
            const int fbEl = (int) val ("fbclip"), gndEl = (int) val ("gndclip");
            const bool asym = val ("asym") > 0.5f;
            const bool gnd = gndEl > 0;
            const int el = gnd ? gndEl : fbEl;
            const int cnt = (int) val (gnd ? "gndcount" : "fbcount") + 1;
            d.setCounts (PedalLabBlock::elementToDiode (el), cnt + (asym ? 1 : 0), cnt);
            clip = gnd ? 1 : 0;
            rs = val ("rseries") * 1000.0;
        }
        else
        {
            d.set ((int) val ("diode"), (int) val ("dcount") + 1);
            clip = (int) val ("clip");
            rs = val ("rseries") * 1000.0;
        }
        FeedbackClipper fbc; fbc.d = d;
        Path p;
        const float range2 = 1.0f;     // Eingang +-1 V
        std::vector<double> ys;
        double ymax = 0.3;
        for (int i = 0; i <= 200; ++i)
        {
            const double x = -range2 + 2.0 * range2 * i / 200.0;
            double y;
            if (clip == 1)
            {
                // statische Loesung (u - v)/Rs = D(v), u = 8-fach verstaerkt
                const double u = x * 8.0;
                double v = 0;
                for (int it = 0; it < 60; ++it)
                {
                    double id, did; d.current (v, id, did);
                    const double F = (u - v) / rs - id, Fp = -1.0 / rs - did;
                    v -= std::clamp (F / Fp, -0.2, 0.2);
                }
                y = d.none ? u : v;
            }
            else y = fbc.solve (x * 8.0 / 10000.0, 10000.0);
            ys.push_back (y);
            ymax = std::max (ymax, std::abs (y));
        }
        ymax = std::min (ymax * 1.2, 9.0);
        for (int i = 0; i <= 200; ++i)
        {
            const float px = a.getX() + a.getWidth() * (float) i / 200.0f;
            const float py = a.getCentreY() - a.getHeight() * 0.5f * (float) (ys[(size_t) i] / ymax);
            if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
        }
        g.setColour (Theme::textFaint);
        g.drawText ("+" + String (ymax / 1.2, 2) + " V", a.withHeight (14).translated (0, 2), Justification::topRight);
        g.setColour (Colours::white.withAlpha (0.08f));
        g.drawHorizontalLine ((int) a.getCentreY(), a.getX(), a.getRight());
        g.drawVerticalLine ((int) a.getCentreX(), a.getY(), a.getBottom());
        g.setColour (col);
        g.strokePath (p, PathStrokeType (2.2f));
        g.setColour (Theme::textFaint);
        g.drawText ("Eingang", a.removeFromBottom (14), Justification::centredRight);
        return;
    }
    drawGrid (range);
    drawCurve (g, a, f, db, range, col);
    g.setColour (Theme::textDim);
    g.drawText (title, r.reduced (14, 6).removeFromTop (14), Justification::topLeft);
}

// ================================================================== BlockEditor
BlockEditor::BlockEditor (TitanProcessor& p) : proc (p), graph (p)
{
    addChildComponent (graph);
    addAndMakeVisible (typeButton);
    addChildComponent (loadButton);
    addChildComponent (irPrev);
    addChildComponent (irNext);
    addChildComponent (windowButton);
    addChildComponent (padButton);
    padButton.setTooltip (juce::String::fromUTF8 ("Vier Boxen in den Ecken: mit einem Punkt stufenlos mischen und abstimmen"));
    padButton.onClick = [this] { openIrPad(); };
    addChildComponent (addButton);
    addAndMakeVisible (powerButton);
    addAndMakeVisible (status);
    status.setFont (Fonts::body (14.0f));
    status.setColour (juce::Label::textColourId, Theme::textDim);
    status.setJustificationType (juce::Justification::centredLeft);

    typeButton.setTooltip ("Block-Typ / Modell wechseln");
    typeButton.onClick = [this] { showTypeMenu(); };
    addButton.onClick = [this] { showTypeMenu(); };
    loadButton.onClick = [this] { loadFile(); };
    irPrev.setTooltip ("Vorherige IR aus dem Ordner „IRs“");
    irNext.setTooltip ("Nächste IR aus dem Ordner „IRs“");
    irPrev.onClick = [this] { stepIR (-1); };
    irNext.onClick = [this] { stepIR (1); };
    windowButton.onClick = [this] { openPluginWindow(); };
    windowButton.setTooltip (juce::String::fromUTF8 ("Öffnet die echte Oberfläche des geladenen VST-Plugins"));
    powerButton.setTooltip ("Block ein/aus");
    startTimerHz (8);
    addButton.setTooltip (juce::String::fromUTF8 ("Baustein in diesen leeren Platz einfügen"));
    loadButton.setTooltip (juce::String::fromUTF8 ("Eine Datei laden (NAM-Modell, Box oder Plugin)"));
}

void BlockEditor::setSlot (int s)
{
    slot = s;
    rebuild (true);
}

void BlockEditor::showTypeMenu()
{
    auto m = ChainView::buildVariantMenu (1);
    if (proc.getSlotType (slot) != BlockType::None)
    {
        m.addSeparator();
        m.addItem (9999, "Block entfernen");
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&typeButton).withMinimumWidth (200), [this] (int r)
    {
        if (r <= 0) return;
        if (r == 9999) proc.clearSlot (slot);
        else proc.setSlotVariant (slot, BlockRegistry::get().variants()[(size_t) (r - 1)]);
        rebuild (true);
        if (onChanged) onChanged();
    });
}

// Naechstes/vorheriges NAM-Modell aus dem Ordner des geladenen Modells (alphabetisch)
void BlockEditor::openIrPad()
{
    if (! onOpenIrPad || dynamic_cast<IrLoaderBlock*> (proc.getSlotBlock (slot)) == nullptr) return;
    IrPadOverlay::Target t;
    const int s = slot;
    auto* pr = &proc;
    t.title = juce::String::fromUTF8 ("VIER-ECKEN-FELD  ·  PLATZ ") + juce::String (s + 1);
    t.colour = BlockRegistry::categoryColour (Category::Cab);
    t.folder = proc.getPresets().getUserIRFolder();
    t.bank = [pr, s]() -> IrBank* { auto* ib = dynamic_cast<IrLoaderBlock*> (pr->getSlotBlock (s)); return ib != nullptr ? &ib->getBank() : nullptr; };
    t.param = [pr, s] (int p) { return pr->getSlotParam (s, p); };
    t.load = [pr, s] (int box, const juce::File& f, juce::String& err) { return pr->loadSlotIr (s, box, f, err); };
    t.clear = [pr, s] (int box) { pr->clearSlotIr (s, box); };
    onOpenIrPad (std::move (t));
}

void BlockEditor::stepIR (int dir)
{
    const auto t0 = proc.getSlotType (slot);
    if (t0 == BlockType::Airwindows)
    {
        const int n = (int) airwindowsEntries().size();
        auto* ab = dynamic_cast<AirwindowsBlock*> (proc.getSlotBlock (slot));
        if (ab == nullptr || n == 0) return;
        const int next = (ab->getEffectIndex() + dir + n) % n;
        proc.setSlotType (slot, BlockType::Airwindows, { { "fx", (float) next } }, proc.isSlotOn (slot));
        rebuild (true);
        if (onChanged) onChanged();
        return;
    }
    const bool isNamType = t0 == BlockType::NamPedal || t0 == BlockType::NamAmp || t0 == BlockType::NamCab || t0 == BlockType::NamSet;
    if (t0 != BlockType::None && t0 != BlockType::Plugin && t0 != BlockType::IrLoader && t0 != BlockType::Custom && ! isNamType)
    {
        // Alle anderen Effekte: durch die Auswahl derselben Kategorie blaettern (z. B. alle Hall-Effekte)
        const auto& reg = BlockRegistry::get();
        const auto cat = reg.info (t0).category;
        const auto& vars = reg.variants();
        std::vector<int> list;
        for (int i = 0; i < (int) vars.size(); ++i)
            if (vars[(size_t) i].type != BlockType::None && vars[(size_t) i].type != BlockType::Plugin && vars[(size_t) i].type != BlockType::Custom
                && reg.info (vars[(size_t) i].type).category == cat)
                list.push_back (i);
        if (list.empty()) return;
        int cur = -1;
        const int stored = variantIdx[(size_t) slot];
        for (int k = 0; k < (int) list.size(); ++k)
            if (list[(size_t) k] == stored && vars[(size_t) stored].type == t0) { cur = k; break; }
        if (cur < 0 && t0 == BlockType::Airwindows)
            if (auto* ab = dynamic_cast<AirwindowsBlock*> (proc.getSlotBlock (slot)))
                for (int k = 0; k < (int) list.size(); ++k)
                {
                    const auto& v = vars[(size_t) list[(size_t) k]];
                    if (v.type == BlockType::Airwindows && v.values.count ("fx") && (int) v.values.at ("fx") == ab->getEffectIndex()) { cur = k; break; }
                }
        if (cur < 0)
            for (int k = 0; k < (int) list.size(); ++k)
                if (vars[(size_t) list[(size_t) k]].type == t0) { cur = k; break; }
        const int n = (int) list.size();
        const int next = cur < 0 ? 0 : (cur + dir + n) % n;
        variantIdx[(size_t) slot] = list[(size_t) next];
        const bool wasOn = proc.isSlotOn (slot);
        proc.setSlotVariant (slot, vars[(size_t) list[(size_t) next]]);
        if (! wasOn) proc.setSlotOn (slot, false);
        status.setText (vars[(size_t) list[(size_t) next]].menuName.fromLastOccurrenceOf ("/", false, false), juce::dontSendNotification);
        rebuild (true);
        if (onChanged) onChanged();
        return;
    }
    if (t0 == BlockType::Plugin)
    {
        const auto fx = proc.getEffectPlugins();
        if (fx.isEmpty()) { status.setText (juce::String::fromUTF8 ("Noch keine Plugins gefunden – „Plugin laden“ → „Plugins suchen“"), juce::dontSendNotification); return; }
        int cur = -1;
        if (auto* pb = dynamic_cast<PluginHostBlock*> (proc.getSlotBlock (slot)))
            if (pb->hasPlugin())
                for (int i = 0; i < fx.size(); ++i)
                    if (fx[i].isDuplicateOf (pb->getDescription())) { cur = i; break; }
        const int next = cur < 0 ? (dir > 0 ? 0 : fx.size() - 1) : (cur + dir + fx.size()) % fx.size();
        juce::String err;
        if (! proc.loadSlotPlugin (slot, fx[next], err)) { status.setText ("Fehler: " + err, juce::dontSendNotification); return; }
        rebuild (true);
        openPluginWindow();
        if (onChanged) onChanged();
        return;
    }
    if (t0 == BlockType::IrLoader)
    {
        auto* ib = dynamic_cast<IrLoaderBlock*> (proc.getSlotBlock (slot));
        if (ib == nullptr) return;
        const auto f = stepFile (ib->getBank().getFile (irBox), proc.getPresets().getUserIRFolder(), IrBank::filePatterns (true), dir);
        if (f == juce::File()) { status.setText (juce::String::fromUTF8 ("Keine IR-Dateien in diesem Ordner"), juce::dontSendNotification); return; }
        juce::String err;
        if (! proc.loadSlotIr (slot, irBox, f, err)) { status.setText ("Fehler: " + err, juce::dontSendNotification); return; }
        status.setText ("Box " + juce::String (irBox + 1) + ": " + f.getFileName(), juce::dontSendNotification);
        return;
    }
    auto* nam = dynamic_cast<NamBlock*> (proc.getSlotBlock (slot));
    if (nam == nullptr) return;
    juce::File folder;
    const juce::String pattern = "*.nam";
    const bool recurse = false;
    {
        const auto cur0 = nam->getModelFile();
        folder = cur0.existsAsFile() ? cur0.getParentDirectory() : proc.getPresets().getUserNamFolder();
    }
    auto files = folder.findChildFiles (juce::File::findFiles, recurse, pattern);
    files.sort();
    if (files.isEmpty())
    {
        status.setText (juce::String::fromUTF8 ("Keine NAM-Dateien in diesem Ordner"), juce::dontSendNotification);
        return;
    }

    const int cur = files.indexOf (nam->getModelFile());
    int next = 0;
    if (cur < 0) next = dir > 0 ? 0 : files.size() - 1;     // noch keine IR aus dem Ordner geladen
    else         next = (cur + dir + files.size()) % files.size();

    juce::String err;
    if (! proc.loadSlotFile (slot, files[next], err))
    {
        status.setText ("Fehler: " + err, juce::dontSendNotification);
        return;
    }
    rebuild (true);
    if (onChanged) onChanged();
    status.setText (files[next].getFileName(), juce::dontSendNotification);
}

void BlockEditor::loadFile()
{
    const auto t = proc.getSlotType (slot);
    if (t == BlockType::Plugin && ! pluginFileMode)
    {
        const auto fx = proc.getEffectPlugins();
        juce::PopupMenu m;
        std::map<juce::String, juce::PopupMenu> byMaker;
        for (int i = 0; i < fx.size(); ++i)
        {
            const auto maker = fx[i].manufacturerName.isNotEmpty() ? fx[i].manufacturerName : juce::String ("Sonstige");
            byMaker[maker].addItem (1000 + i, fx[i].name + "  (" + fx[i].pluginFormatName + ")");
        }
        m.addSectionHeader ("Gefundene Effekt-Plugins (" + juce::String (fx.size()) + ")");
        if (fx.isEmpty()) m.addItem (-1, juce::String::fromUTF8 ("(noch keine – erst „Plugins suchen“)"), false);
        for (auto& [maker, sub] : byMaker) m.addSubMenu (maker, sub);
        m.addSeparator();
        m.addItem (1, juce::String::fromUTF8 ("Plugins suchen / verwalten …"));
        m.addItem (2, juce::String::fromUTF8 ("Plugin-Datei direkt wählen …"));
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&loadButton).withMinimumWidth (260), [this, fx] (int r)
        {
            if (r == 1) { PluginManagerWindow::show (proc); return; }
            if (r == 2) { pluginFileMode = true; loadFile(); pluginFileMode = false; return; }
            if (r < 1000 || r - 1000 >= fx.size()) return;
            juce::String err;
            const bool ok = proc.loadSlotPlugin (slot, fx[r - 1000], err);
            rebuild (true);
            if (ok) openPluginWindow();
            else status.setText ("Fehler: " + err, juce::dontSendNotification);
            if (onChanged) onChanged();
        });
        return;
    }
    if (t == BlockType::IrLoader)
    {
        juce::PopupMenu m;
        auto* ib = dynamic_cast<IrLoaderBlock*> (proc.getSlotBlock (slot));
        for (int i = 0; i < IrBank::kSlots; ++i)
        {
            const auto nm = ib != nullptr && ib->getBank().isLoaded (i) ? ib->getBank().getName (i) : juce::String::fromUTF8 ("leer");
            m.addItem (10 + i, "Box " + juce::String (i + 1) + juce::String::fromUTF8 (" laden …   (") + nm + ")", true, i == irBox);
        }
        m.addSeparator();
        for (int i = 0; i < IrBank::kSlots; ++i) m.addItem (20 + i, "Box " + juce::String (i + 1) + " entfernen");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&loadButton).withMinimumWidth (260), [this] (int r)
        {
            if (r >= 20 && r < 24) { proc.clearSlotIr (slot, r - 20); rebuild (true); return; }
            if (r < 10 || r >= 14) return;
            irBox = r - 10;
            chooser = std::make_unique<juce::FileChooser> ("Impulsantwort laden", proc.getPresets().getUserIRFolder(), IrBank::filePatterns());
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f == juce::File()) return;
                juce::String err;
                if (! proc.loadSlotIr (slot, irBox, f, err)) status.setText ("Fehler: " + err, juce::dontSendNotification);
                else status.setText ("Box " + juce::String (irBox + 1) + ": " + f.getFileName(), juce::dontSendNotification);
                rebuild (true);
                if (onChanged) onChanged();
            });
        });
        return;
    }
    if (t == BlockType::Custom)
    {
        // Schnellauswahl aus dem Ordner "Effekte" + Datei waehlen + Ordner oeffnen
        const auto folder = proc.getPresets().getUserEffectFolder();
        auto files = folder.findChildFiles (juce::File::findFiles, true, "*.dtmeff");
        files.sort();
        juce::PopupMenu m;
        m.addSectionHeader ("Eigene Effekte");
        for (int i = 0; i < files.size(); ++i)
            m.addItem (100 + i, files[i].getRelativePathFrom (folder).upToLastOccurrenceOf (".dtmeff", false, true));
        if (files.isEmpty()) m.addItem (-1, "(Ordner ist leer)", false);
        m.addSeparator();
        m.addItem (1, juce::String::fromUTF8 ("Andere Datei wählen …"));
        m.addItem (2, juce::String::fromUTF8 ("Ordner „Effekte“ öffnen"));
        m.addItem (3, "Effekt neu laden (nach dem Bearbeiten)");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&loadButton).withMinimumWidth (240), [this, files, folder] (int r)
        {
            juce::File f;
            if (r >= 100 && r - 100 < files.size()) f = files[r - 100];
            else if (r == 2) { folder.startAsProcess(); return; }
            else if (r == 3)
            {
                if (auto* cb = dynamic_cast<CustomBlock*> (proc.getSlotBlock (slot))) f = cb->getEffectFile();
                if (f == juce::File()) return;
            }
            else if (r == 1)
            {
                chooser = std::make_unique<juce::FileChooser> ("Eigenen Effekt laden", folder, "*.dtmeff");
                chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
                {
                    const auto picked = fc.getResult();
                    if (picked == juce::File()) return;
                    juce::String err;
                    if (! proc.loadSlotFile (slot, picked, err)) status.setText ("Fehler: " + err, juce::dontSendNotification);
                    rebuild (true);
                    if (onChanged) onChanged();
                });
                return;
            }
            if (f == juce::File()) return;
            juce::String err;
            if (! proc.loadSlotFile (slot, f, err)) status.setText ("Fehler: " + err, juce::dontSendNotification);
            rebuild (true);
            if (onChanged) onChanged();
        });
        return;
    }
    juce::String filter = IrBank::filePatterns();
    juce::File start = proc.getPresets().getUserIRFolder();
    juce::String title = "Impulsantwort (WAV) laden";
    if (t == BlockType::NamSet) { filter = "*.dtmset"; start = NamSetFile::setsFolder(); title = juce::String::fromUTF8 ("Regler-Set laden"); }
    if (t == BlockType::NamPedal || t == BlockType::NamAmp || t == BlockType::NamCab)
    {
        filter = t == BlockType::NamCab ? "*.nam;*.wav" : "*.nam";
        start = proc.getPresets().getUserNamFolder();
        title = "NAM-Modell laden";
    }
    else if (t == BlockType::Plugin)
    {
       #if JUCE_MAC
        filter = "*.vst3;*.component";
        start = juce::File ("/Library/Audio/Plug-Ins/VST3");
       #elif JUCE_WINDOWS
        filter = "*.vst3";
        start = juce::File ("C:\\Program Files\\Common Files\\VST3");
       #else
        filter = "*.vst3";
       #endif
        title = "VST3-Plugin laden";
    }
    chooser = std::make_unique<juce::FileChooser> (title, start, filter);
    auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    if (t == BlockType::Plugin) chooserFlags |= juce::FileBrowserComponent::canSelectDirectories; // .vst3 kann ein Bundle-Ordner sein
    chooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (f == juce::File()) return;
        juce::String err;
        const bool ok = proc.loadSlotFile (slot, f, err);
        rebuild (true);
        if (ok) openPluginWindow();
        if (! ok)
        {
            // Fehlertext stehen lassen (der Timer wuerde ihn sonst sofort wieder ueberschreiben)
            lastStatus = proc.getSlotBlock (slot) != nullptr ? proc.getSlotBlock (slot)->getStatusText() : juce::String();
            status.setText ("Fehler: " + err, juce::dontSendNotification);
        }
        if (onChanged) onChanged();
    });
}

void BlockEditor::openPluginWindow()
{
    auto* pb = dynamic_cast<PluginHostBlock*> (proc.getSlotBlock (slot));
    if (pb == nullptr) return;
    if (! pb->hasPlugin()) { status.setText (juce::String::fromUTF8 ("Noch kein Plugin geladen – „Plugin laden …“"), juce::dontSendNotification); return; }
    pb->showEditor();
}

void BlockEditor::rebuild (bool force)
{
    const auto t = proc.getSlotType (slot);
    auto* b = proc.getSlotBlock (slot);
    if (! force && t == shownType && b == shownBlock) return;
    shownType = t;
    shownBlock = b;
    controls.clear();
    powerAttach.reset();

    const bool empty = t == BlockType::None;
    addButton.setVisible (empty);
    typeButton.setVisible (! empty);
    powerButton.setVisible (! empty);
    graph.setVisible (! empty && GraphPanel::hasGraph (t));
    graph.setSlot (slot);
    const auto& info = BlockRegistry::get().info (t);
    loadButton.setVisible (! empty && info.hasFile);
    const bool isNam = t == BlockType::NamPedal || t == BlockType::NamAmp || t == BlockType::NamCab;
    const bool isSet = t == BlockType::NamSet;
    const bool isAw = t != BlockType::None && ! isNam && ! isSet && t != BlockType::IrLoader && t != BlockType::Custom, isIr = t == BlockType::IrLoader;
    irPrev.setVisible (t != BlockType::None && (isNam || isAw || isIr));
    irNext.setVisible (t != BlockType::None && (isNam || isAw || isIr));
    irPrev.setTooltip (isAw ? juce::String::fromUTF8 ("Vorheriger Effekt") : isIr ? juce::String::fromUTF8 ("Vorherige IR aus demselben Ordner (für die zuletzt gewählte Box)") : juce::String::fromUTF8 ("Vorheriges NAM-Modell aus demselben Ordner"));
    irNext.setTooltip (isAw ? juce::String::fromUTF8 ("Nächster Effekt") : isIr ? juce::String::fromUTF8 ("Nächste IR aus demselben Ordner (für die zuletzt gewählte Box)") : juce::String::fromUTF8 ("Nächstes NAM-Modell aus demselben Ordner"));
    padButton.setVisible (isIr);
    windowButton.setVisible (t == BlockType::Plugin);
    windowButton.setButtonText (juce::String::fromUTF8 ("VST-Fenster öffnen"));
    loadButton.setButtonText (t == BlockType::Plugin ? juce::String::fromUTF8 ("Plugin laden …")
                              : t == BlockType::Custom ? juce::String::fromUTF8 ("Effekt laden …")
                              : t == BlockType::IrLoader ? juce::String::fromUTF8 ("Boxen laden …") : juce::String::fromUTF8 ("Modell laden …"));

    if (! empty)
    {
        const auto col = BlockRegistry::categoryColour (info.category);
        powerButton.getProperties().set ("accent", (juce::int64) col.getARGB());
        typeButton.getProperties().set ("accent", (juce::int64) col.getARGB());
        windowButton.getProperties().set ("accent", (juce::int64) col.getARGB());
        auto* onP = proc.getSlotOnParam (slot);
        powerAttach = std::make_unique<juce::ParameterAttachment> (*onP, [this] (float v)
        {
            powerButton.setToggleState (v >= 0.5f, juce::dontSendNotification);
            if (onChanged) onChanged();
        });
        powerButton.onClick = [this] { powerAttach->setValueAsCompleteGesture (powerButton.getToggleState() ? 1.0f : 0.0f); };
        powerAttach->sendInitialUpdate();

        // Eigener Effekt: Namen, Bereiche und Anzahl der Regler kommen aus der .dtmeff-Datei
        std::vector<ParamSpec> specs = info.params;
        std::vector<bool> visible (specs.size(), true);
        if (t == BlockType::Custom)
        {
            const auto* cb = dynamic_cast<CustomBlock*> (b);
            const size_t np = (cb != nullptr && cb->isResourceLoaded()) ? cb->getDef().params.size() : 0;
            for (size_t i = 0; i < (size_t) EffectDef::maxParams; ++i)
            {
                visible[i] = i < np;
                if (i < np) specs[i] = cb->getDef().params[i].spec;
            }
        }
        if (t == BlockType::Airwindows)
        {
            const auto* ab = dynamic_cast<AirwindowsBlock*> (b);
            const int np = ab != nullptr ? ab->numParams() : 0;
            for (size_t i = 0; i < specs.size(); ++i)
            {
                visible[i] = (int) i < np;
                if ((int) i < np) specs[i].name = ab->paramName ((int) i);
            }
        }
        // Reihenfolge: Auswahlfelder, Drehregler, Schalter
        for (int pass = 0; pass < 3; ++pass)
            for (size_t i = 0; i < specs.size(); ++i)
            {
                if (! visible[i]) continue;
                const auto& sp = specs[i];
                const int kind = sp.type == PType::Choice ? 0 : sp.type == PType::Float ? 1 : 2;
                if (kind != pass) continue;
                auto* c = controls.add (new ParamControl (proc, proc.getSlotParam (slot, (int) i), sp, col, true));
                addAndMakeVisible (c);
            }
    }
    lastStatus = {};
    status.setText (b != nullptr ? b->getStatusText() : juce::String(), juce::dontSendNotification);
    resized();
    repaint();
}

void BlockEditor::timerCallback()
{
    // Status (z. B. NAM/IR) und MIDI-Plaketten aktuell halten
    if (auto* b = proc.getSlotBlock (slot))
    {
        const auto s = b->getStatusText();
        if (s != lastStatus) { lastStatus = s; status.setText (s, juce::dontSendNotification); }
    }
    for (auto* c : controls) c->updateMidiBadge();
    if (proc.getMidi().getLearnParam() >= 0 || learnWasActive)
    {
        for (auto* c : controls) c->repaint();
        learnWasActive = proc.getMidi().getLearnParam() >= 0;
    }
    rebuild (false);
}

void BlockEditor::resized()
{
    auto r = getLocalBounds().reduced (18, 10);
    auto top = r.removeFromTop (54);
    // Titelbereich links: wird gemalt
    auto right = top.removeFromRight (padButton.isVisible() ? 690 : 520);
    powerButton.setBounds (right.removeFromRight (60).withSizeKeepingCentre (52, 28));
    right.removeFromRight (10);
    typeButton.setBounds (right.removeFromRight (150).withSizeKeepingCentre (150, 32));
    right.removeFromRight (10);
    if (loadButton.isVisible()) loadButton.setBounds (right.removeFromRight (140).withSizeKeepingCentre (140, 32));
    if (irNext.isVisible())
    {
        right.removeFromRight (6);
        irNext.setBounds (right.removeFromRight (40).withSizeKeepingCentre (40, 32));
        irPrev.setBounds (right.removeFromRight (40).withSizeKeepingCentre (40, 32));
        right.removeFromRight (6);
        if (padButton.isVisible()) padButton.setBounds (right.removeFromRight (170).withSizeKeepingCentre (170, 32));
    }
    status.setBounds (top.withTrimmedLeft (0).removeFromBottom (18).withTrimmedLeft (22));

    r.removeFromTop (8);
    if (shownType == BlockType::None)
    {
        addButton.setBounds (r.withSizeKeepingCentre (260, 54));
        return;
    }
    if (windowButton.isVisible())
    {
        // VST: grosser Knopf fuer das echte Plugin-Fenster, Regler (Eingang/Ausgang/Mix) daneben
        windowButton.setBounds (r.removeFromRight (360).removeFromTop (120).withSizeKeepingCentre (340, 96));
        r.removeFromRight (16);
    }
    if (graph.isVisible())
    {
        auto g = r.removeFromRight (400);
        graph.setBounds (g.withHeight (juce::jmin (g.getHeight(), 260)));
        r.removeFromRight (16);
    }

    // Zeile 1: Auswahlfelder + Schalter, darunter Drehregler
    int x = r.getX(), y = r.getY();
    const int comboW = 176, boolW = 120, rowH = 62, knobW = 116, knobH = 142;
    bool anyRow1 = false;
    for (auto* c : controls)
        if (c->getKind() != PType::Float)
        {
            const int w = c->getKind() == PType::Choice ? comboW : boolW;
            if (x + w > r.getRight()) { x = r.getX(); y += rowH; }
            c->setBounds (x, y, w, rowH);
            x += w + 8;
            anyRow1 = true;
        }
    if (anyRow1) y += rowH + 8;
    x = r.getX();
    for (auto* c : controls)
        if (c->getKind() == PType::Float)
        {
            if (x + knobW > r.getRight()) { x = r.getX(); y += knobH + 4; }
            c->setBounds (x, y, knobW, knobH);
            x += knobW + 4;
        }
}

void BlockEditor::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    g.setColour (drawSkinArea (g, *this, SkinImages::panel) ? Theme::panel.withAlpha (SkinImages::panelOpacity) : Theme::panel);
    g.fillRect (r);
    g.setColour (Theme::line);
    g.drawHorizontalLine (0, 0, r.getRight());

    const auto t = proc.getSlotType (slot);
    const auto& info = BlockRegistry::get().info (t);
    auto area = getLocalBounds().reduced (18, 10);
    auto top = area.removeFromTop (54).toFloat();
    if (t == BlockType::None)
    {
        g.setColour (Theme::textDim);
        g.setFont (Fonts::title (22.0f));
        g.drawText ("PLATZ " + String (slot + 1) + juce::String::fromUTF8 ("  –  LEER"), top, Justification::centredLeft);
        g.setFont (Fonts::body (15.0f));
        g.setColour (Theme::textFaint);
        g.drawText ("Klicke auf \"Block einsetzen\" oder auf das + in der Signalkette.", area.toFloat().withTrimmedTop (80), Justification::centredTop);
        return;
    }
    const auto col = BlockRegistry::categoryColour (info.category);
    g.setColour (col);
    g.fillRoundedRectangle (top.withWidth (6).withTrimmedTop (4).withTrimmedBottom (4), 3.0f);
    g.setColour (Theme::text);
    g.setFont (Fonts::title (26.0f));
    auto titleR = top.withTrimmedLeft (22).removeFromTop (32);
    String name = info.name.toUpperCase();
    g.drawText (name, titleR, Justification::centredLeft);
    g.setFont (Fonts::label (14.0f));
    g.setColour (col);
    g.drawText (BlockRegistry::categoryName (info.category).toUpperCase() + juce::String::fromUTF8 ("  ·  PLATZ ") + String (slot + 1),
                titleR.translated (0, 0).withX (titleR.getX() + GlyphArrangement::getStringWidth (Fonts::title (26.0f), name) + 16).withWidth (220),
                Justification::centredLeft);

    // Beschreibung (wenn kein Status)
    if (status.getText().isEmpty())
    {
        g.setColour (Theme::textFaint);
        g.setFont (Fonts::body (13.5f));
        g.drawFittedText (info.description, top.withTrimmedLeft (22).removeFromBottom (20).withTrimmedRight (530).toNearestInt(), Justification::centredLeft, 1, 0.8f);
    }
}
} // namespace dtm
