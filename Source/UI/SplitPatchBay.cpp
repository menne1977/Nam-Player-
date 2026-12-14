#include "SplitPatchBay.h"
#include "LookAndFeel.h"

namespace dtm
{
namespace
{
const ParamSpec* specOf (const juce::String& id)
{
    for (const auto& d : splitParamDefs())
        if (d.id == id) return &d.spec;
    return nullptr;
}
float toDb (float lin) { return lin > 1.0e-6f ? 20.0f * std::log10 (lin) : -100.0f; }
juce::String laneTitle (int l) { return "NAM " + juce::String (l + 1); }
}

SplitPatchBay::SplitPatchBay (TitanProcessor& p) : proc (p)
{
    setRepaintsOnMouseActivity (false);
    startTimerHz (30);
}

SplitPatchBay::~SplitPatchBay() = default;

juce::Colour SplitPatchBay::laneCol (int l) const
{
    return l == 0 ? Theme::laneA : l == 1 ? Theme::laneB : Theme::laneC;
}

juce::StringArray SplitPatchBay::templateNames()
{
    return { juce::String::fromUTF8 ("Parallel: Eingang → NAM 1 | 2 | 3 → Ausgang"),
             juce::String::fromUTF8 ("Reihe: Eingang → NAM 1 → 2 → 3 → Ausgang"),
             juce::String::fromUTF8 ("(NAM 1 → 2) | NAM 3"),
             juce::String::fromUTF8 ("NAM 1 | (NAM 2 → 3)"),
             juce::String::fromUTF8 ("NAM 1 → (NAM 2 | NAM 3)"),
             juce::String::fromUTF8 ("Nur NAM 1"),
             juce::String::fromUTF8 ("Alle Kabel abziehen") };
}

// ------------------------------------------------------------------ Parameter
float SplitPatchBay::real (const juce::String& id) const
{
    if (auto* s = specOf (id))
        if (auto* p = proc.splitParam (id))
            return s->toReal (p->getValue());
    return 0.0f;
}

void SplitPatchBay::setReal (const juce::String& id, float v)
{
    auto* s = specOf (id);
    auto* p = proc.splitParam (id);
    if (s == nullptr || p == nullptr) return;
    const float norm = s->toNorm (v);
    if (std::abs (p->getValue() - norm) < 1.0e-6f) return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (norm);
    p->endChangeGesture();
}

int SplitPatchBay::mode() const { return juce::jlimit (0, 2, juce::roundToInt (real ("sp_mode"))); }

float SplitPatchBay::effFromIn (int l) const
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

float SplitPatchBay::effSend (int l, int j) const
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

bool SplitPatchBay::effAudible (int l) const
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
    return a;
}

// Parallel/Reihe sind feste Schaltungen. Sobald man selbst steckt, wird die aktuelle
// Schaltung in die freie Matrix uebernommen und auf "Frei" umgestellt.
void SplitPatchBay::ensureFree()
{
    if (mode() == 0) return;
    float fi[3], snd[3][3] {};
    bool aud[3];
    for (int l = 0; l < 3; ++l)
    {
        fi[l] = effFromIn (l);
        aud[l] = effAudible (l);
        for (int j = 0; j < 3; ++j) if (j != l) snd[l][j] = effSend (l, j);
    }
    setReal ("sp_mode", 0.0f);
    for (int l = 0; l < 3; ++l)
    {
        setReal (splitLaneId (l, "fi"), fi[l]);
        for (int j = 0; j < 3; ++j) if (j != l) setReal (splitLaneId (l, "f" + juce::String (j)), snd[l][j]);
        setReal (splitLaneId (l, "oon"), aud[l] ? 1.0f : 0.0f);
        if (aud[l] && real (splitLaneId (l, "olvl")) <= -59.5f) setReal (splitLaneId (l, "olvl"), 0.0f);
    }
}

std::vector<SplitPatchBay::Cable> SplitPatchBay::cables() const
{
    std::vector<Cable> c;
    for (int l = 0; l < 3; ++l)
    {
        const float fi = effFromIn (l);
        if (fi > 0.5f) c.push_back ({ kIn, l, fi });
        for (int j = 0; j < 3; ++j)
            if (j != l) { const float f = effSend (l, j); if (f > 0.5f) c.push_back ({ j, l, f }); }
        if (effAudible (l)) c.push_back ({ l, kOut, mode() == 2 ? 0.0f : real (splitLaneId (l, "olvl")) });
    }
    return c;
}

void SplitPatchBay::connect (int from, int to)
{
    if (from == to || to == kIn || from == kOut) return;
    ensureFree();
    if (to == kOut)
    {
        setReal (splitLaneId (from, "oon"), 1.0f);
        if (real (splitLaneId (from, "olvl")) <= -59.5f) setReal (splitLaneId (from, "olvl"), 0.0f);
    }
    else
    {
        setReal (splitLaneId (to, from == kIn ? juce::String ("fi") : "f" + juce::String (from)), 100.0f);
        setReal (splitLaneId (to, "on"), 1.0f);
    }
    if (from >= 0) setReal (splitLaneId (from, "on"), 1.0f);
    setReal ("sp_on", 1.0f);
    if (onWiringChanged) onWiringChanged();
    repaint();
}

void SplitPatchBay::disconnect (const Cable& c)
{
    ensureFree();
    if (c.to == kOut) setReal (splitLaneId (c.from, "oon"), 0.0f);
    else setReal (splitLaneId (c.to, c.from == kIn ? juce::String ("fi") : "f" + juce::String (c.from)), 0.0f);
    if (onWiringChanged) onWiringChanged();
    repaint();
}

void SplitPatchBay::setAmount (const Cable& c, float amount)
{
    ensureFree();
    if (c.to == kOut) setReal (splitLaneId (c.from, "olvl"), amount);
    else setReal (splitLaneId (c.to, c.from == kIn ? juce::String ("fi") : "f" + juce::String (c.from)), amount);
    if (onWiringChanged) onWiringChanged();
    repaint();
}

void SplitPatchBay::applyTemplate (int t)
{
    setReal ("sp_mode", 0.0f);
    setReal ("sp_on", 1.0f);
    float fi[3] {}, snd[3][3] {};
    bool aud[3] {}, on[3] {};
    switch (t)
    {
        case 0: for (int l = 0; l < 3; ++l) { fi[l] = 100; aud[l] = on[l] = true; } break;
        case 1: fi[0] = 100; snd[1][0] = 100; snd[2][1] = 100; aud[2] = true; on[0] = on[1] = on[2] = true; break;
        case 2: fi[0] = 100; snd[1][0] = 100; fi[2] = 100; aud[1] = aud[2] = true; on[0] = on[1] = on[2] = true; break;
        case 3: fi[0] = 100; fi[1] = 100; snd[2][1] = 100; aud[0] = aud[2] = true; on[0] = on[1] = on[2] = true; break;
        case 4: fi[0] = 100; snd[1][0] = 100; snd[2][0] = 100; aud[1] = aud[2] = true; on[0] = on[1] = on[2] = true; break;
        case 5: fi[0] = 100; aud[0] = on[0] = true; break;
        default: break;
    }
    for (int l = 0; l < 3; ++l)
    {
        setReal (splitLaneId (l, "fi"), fi[l]);
        for (int j = 0; j < 3; ++j) if (j != l) setReal (splitLaneId (l, "f" + juce::String (j)), snd[l][j]);
        setReal (splitLaneId (l, "oon"), aud[l] ? 1.0f : 0.0f);
        if (aud[l] && real (splitLaneId (l, "olvl")) <= -59.5f) setReal (splitLaneId (l, "olvl"), 0.0f);
        if (t != 6) setReal (splitLaneId (l, "on"), on[l] ? 1.0f : 0.0f);
    }
    if (onWiringChanged) onWiringChanged();
    repaint();
}

// ------------------------------------------------------------------ Geometrie
void SplitPatchBay::resized()
{
    auto r = getLocalBounds().toFloat().reduced (10.0f, 8.0f);
    const float mh = juce::jmin (150.0f, r.getHeight() - 70.0f);
    inBox = r.removeFromLeft (96.0f).withHeight (mh).withY (r.getY() + 16.0f);
    outBox = r.removeFromRight (96.0f).withHeight (mh).withY (r.getY() + 16.0f);
    r.reduce (40.0f, 0.0f);
    const float gap = 70.0f;
    const float w = (r.getWidth() - 2.0f * gap) / 3.0f;
    for (int l = 0; l < 3; ++l)
        laneBox[l] = juce::Rectangle<float> (r.getX() + l * (w + gap), r.getY(), w, r.getHeight())
                         .withSizeKeepingCentre (w, juce::jmin (150.0f, r.getHeight() - 70.0f)).withY (r.getY() + 16.0f);
}

juce::Point<float> SplitPatchBay::outJack (int node) const
{
    const auto& b = node == kIn ? inBox : laneBox[node];
    return { b.getRight(), b.getCentreY() };
}

juce::Point<float> SplitPatchBay::inJack (int node) const
{
    const auto& b = node == kOut ? outBox : laneBox[node];
    return { b.getX(), b.getCentreY() };
}

juce::Path SplitPatchBay::cablePath (juce::Point<float> a, juce::Point<float> b) const
{
    juce::Path p;
    p.startNewSubPath (a);
    const float dx = b.x - a.x;
    bool crosses = false;   // laeuft das Kabel ueber ein anderes Modul? Dann unten herum fuehren
    for (const auto& lb : laneBox)
        if (lb.getX() > a.x + 4.0f && lb.getRight() < b.x - 4.0f) crosses = true;
    if (dx > 20.0f && crosses)
    {
        const float low = laneBox[0].getBottom() + 22.0f + std::fmod (a.x * 0.37f + b.x * 0.11f, 18.0f);
        p.cubicTo (a.x + 50.0f, a.y + 10.0f, a.x + 10.0f, low, a.x + 70.0f, low);
        p.lineTo (b.x - 70.0f, low);
        p.cubicTo (b.x - 10.0f, low, b.x - 50.0f, b.y + 10.0f, b.x, b.y);
    }
    else if (dx > 20.0f)
    {
        const float sag = juce::jmin (60.0f, 18.0f + std::abs (dx) * 0.08f);
        p.cubicTo (a.x + dx * 0.45f, a.y + sag, b.x - dx * 0.45f, b.y + sag, b.x, b.y);
    }
    else
    {
        // rueckwaerts: unter den Modulen herum
        const float low = laneBox[0].getBottom() + 40.0f;
        p.cubicTo (a.x + 60.0f, a.y + 30.0f, a.x + 40.0f, low, a.x - 10.0f, low);
        p.lineTo (b.x + 10.0f, low);
        p.cubicTo (b.x - 40.0f, low, b.x - 60.0f, b.y + 30.0f, b.x, b.y);
    }
    return p;
}

int SplitPatchBay::hitOutJack (juce::Point<float> p) const
{
    if (p.getDistanceFrom (outJack (kIn)) < 16.0f) return kIn;
    for (int l = 0; l < 3; ++l) if (p.getDistanceFrom (outJack (l)) < 16.0f) return l;
    return -2;
}

int SplitPatchBay::hitInJack (juce::Point<float> p) const
{
    if (p.getDistanceFrom (inJack (kOut)) < 18.0f || outBox.contains (p)) return kOut;
    for (int l = 0; l < 3; ++l) if (p.getDistanceFrom (inJack (l)) < 18.0f || laneBox[l].contains (p)) return l;
    return -2;
}

int SplitPatchBay::hitCable (juce::Point<float> p) const
{
    const auto cs = cables();
    for (int i = 0; i < (int) cs.size(); ++i)
    {
        auto path = cablePath (outJack (cs[(size_t) i].from), inJack (cs[(size_t) i].to));
        juce::Point<float> nearest;
        path.getNearestPoint (p, nearest);
        if (nearest.getDistanceFrom (p) < 7.0f) return i;
    }
    return -1;
}

int SplitPatchBay::hitModule (juce::Point<float> p) const
{
    for (int l = 0; l < 3; ++l) if (laneBox[l].contains (p)) return l;
    return -2;
}

// ------------------------------------------------------------------ Maus
void SplitPatchBay::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position;
    const int oj = hitOutJack (p);
    if (oj != -2) { dragFrom = oj; dragPos = p; repaint(); return; }
    const int c = hitCable (p);
    if (c >= 0) { showCableMenu (cables()[(size_t) c]); return; }
    const int m = hitModule (p);
    if (m >= 0) { showModuleMenu (m); return; }
    if (inBox.contains (p)) { dragFrom = kIn; dragPos = p; repaint(); }
}

void SplitPatchBay::mouseDrag (const juce::MouseEvent& e)
{
    if (dragFrom == -2) return;
    dragPos = e.position;
    repaint();
}

void SplitPatchBay::mouseUp (const juce::MouseEvent& e)
{
    if (dragFrom == -2) return;
    const int to = hitInJack (e.position);
    const int from = dragFrom;
    dragFrom = -2;
    if (to != -2) connect (from, to);
    repaint();
}

void SplitPatchBay::mouseMove (const juce::MouseEvent& e)
{
    const int c = hitCable (e.position);
    const bool jack = hitOutJack (e.position) != -2;
    setMouseCursor (jack ? juce::MouseCursor::CrosshairCursor : (c >= 0 || hitModule (e.position) >= 0) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (c != hoverCable) { hoverCable = c; repaint(); }
}

void SplitPatchBay::showCableMenu (const Cable& c)
{
    juce::PopupMenu m;
    const juce::String from = c.from == kIn ? juce::String ("Eingang") : laneTitle (c.from);
    const juce::String to = c.to == kOut ? juce::String ("Ausgang") : laneTitle (c.to);
    m.addSectionHeader ("Kabel " + from + juce::String::fromUTF8 (" → ") + to);
    std::vector<float> vals;
    if (c.to == kOut)
    {
        vals = { -12.0f, -6.0f, -3.0f, 0.0f, 3.0f, 6.0f };
        for (size_t i = 0; i < vals.size(); ++i)
            m.addItem (10 + (int) i, "Pegel " + juce::String (vals[i], 0) + " dB", true, std::abs (c.amount - vals[i]) < 0.5f);
    }
    else
    {
        vals = { 25.0f, 50.0f, 75.0f, 100.0f, 150.0f, 200.0f };
        for (size_t i = 0; i < vals.size(); ++i)
            m.addItem (10 + (int) i, "Menge " + juce::String (vals[i], 0) + " %", true, std::abs (c.amount - vals[i]) < 0.5f);
    }
    m.addSeparator();
    m.addItem (1, "Kabel abziehen");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea ({ juce::Desktop::getMousePosition(), juce::Desktop::getMousePosition() }),
                     [this, c, vals] (int r)
    {
        if (r == 1) disconnect (c);
        else if (r >= 10 && r - 10 < (int) vals.size()) setAmount (c, vals[(size_t) (r - 10)]);
    });
}

void SplitPatchBay::showModuleMenu (int lane)
{
    const bool on = real (splitLaneId (lane, "on")) >= 0.5f;
    juce::PopupMenu m;
    m.addSectionHeader (laneTitle (lane));
    m.addItem (1, on ? juce::String::fromUTF8 ("Ausschalten (Bypass)") : juce::String ("Einschalten"));
    m.addItem (2, juce::String::fromUTF8 ("NAM-Modell laden …"));
    m.addItem (3, juce::String::fromUTF8 ("Mit Ausgang verbinden"), ! effAudible (lane));
    m.addItem (4, juce::String::fromUTF8 ("Alle Kabel dieser Spur abziehen"));
    m.addItem (5, juce::String::fromUTF8 ("Clip-Anzeige zurücksetzen"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea ({ juce::Desktop::getMousePosition(), juce::Desktop::getMousePosition() }),
                     [this, lane, on] (int r)
    {
        if (r == 1) { setReal (splitLaneId (lane, "on"), on ? 0.0f : 1.0f); if (onWiringChanged) onWiringChanged(); }
        if (r == 2 && onLoadNam) onLoadNam (lane);
        if (r == 3) connect (lane, kOut);
        if (r == 4)
            for (const auto& c : cables())
                if (c.from == lane || c.to == lane) disconnect (c);
        if (r == 5) for (auto& mt : laneMeters[(size_t) lane]) mt.clip = false;
        repaint();
    });
}

// ------------------------------------------------------------------ Anzeige
void SplitPatchBay::feed (Meter& m, float peak)
{
    const float db = toDb (peak);
    m.disp = std::max (db, m.disp - 1.2f);   // ~36 dB/s Ruecklauf
    if (db >= m.hold) { m.hold = db; m.holdTicks = 45; }
    else if (--m.holdTicks <= 0) m.hold = std::max (m.hold - 1.0f, -100.0f);
    if (peak >= 0.999f) m.clip = true;
}

void SplitPatchBay::timerCallback()
{
    auto& sr = proc.getSplit();
    for (int l = 0; l < 3; ++l)
        for (int s = 0; s < 3; ++s) feed (laneMeters[(size_t) l][(size_t) s], sr.takeLanePeak (l, s));
    for (int w = 0; w < 2; ++w) feed (masterMeters[(size_t) w], sr.takeMasterPeak (w));
    if (isShowing()) repaint();
}

void SplitPatchBay::drawMeter (juce::Graphics& g, juce::Rectangle<float> r, const Meter& m, const juce::String& label, juce::Colour)
{
    using namespace juce;
    auto lab = r.removeFromLeft (34.0f);
    auto val = r.removeFromRight (52.0f);
    g.setColour (Theme::textDim);
    g.setFont (Fonts::label (12.0f));
    g.drawText (label, lab, Justification::centredLeft);

    auto bar = r.reduced (0.0f, 3.0f);
    g.setColour (Theme::bgDeep);
    g.fillRoundedRectangle (bar, 2.0f);
    auto pos = [&bar] (float db) { return bar.getX() + bar.getWidth() * jlimit (0.0f, 1.0f, (db + 60.0f) / 66.0f); };   // -60 .. +6 dB
    const float x = pos (m.disp);
    // Farbverlauf gruen -> gelb -> rot
    ColourGradient grad (Colour (0xff3ecf6e), pos (-60.0f), 0, Colour (0xffef4444), pos (6.0f), 0, false);
    grad.addColour ((pos (-12.0f) - bar.getX()) / bar.getWidth(), Colour (0xff3ecf6e));
    grad.addColour ((pos (-3.0f) - bar.getX()) / bar.getWidth(), Colour (0xfffbbf24));
    grad.addColour ((pos (0.0f) - bar.getX()) / bar.getWidth(), Colour (0xffff8a3d));
    g.setGradientFill (grad);
    g.fillRoundedRectangle (bar.withRight (x), 2.0f);
    // 0-dB-Marke und Spitzenwert
    g.setColour (Theme::text.withAlpha (0.5f));
    g.fillRect (pos (0.0f) - 0.5f, bar.getY() - 1.0f, 1.0f, bar.getHeight() + 2.0f);
    if (m.hold > -60.0f)
    {
        g.setColour (m.hold > 0.0f ? Theme::bad : Theme::text);
        g.fillRect (pos (m.hold) - 1.0f, bar.getY(), 2.0f, bar.getHeight());
    }
    g.setColour (m.clip ? Theme::bad : (m.hold > -3.0f ? Theme::warn : Theme::textDim));
    g.setFont (Fonts::body (11.5f));
    g.drawText (m.hold <= -99.0f ? String ("-inf") : String (m.hold, 1) + " dB", val, Justification::centredRight);
}

void SplitPatchBay::paint (juce::Graphics& g)
{
    using namespace juce;
    g.setColour (Theme::bgDeep);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    g.setColour (Theme::line);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 8.0f, 1.0f);

    const bool rackOn = real ("sp_on") >= 0.5f;
    g.setColour (Theme::textFaint);
    g.setFont (Fonts::label (12.0f));
    g.drawText (String::fromUTF8 ("STECKFELD  ·  Kabel von einer rechten Buchse auf ein Modul ziehen  ·  Kabel anklicken = Pegel / abziehen  ·  Modul anklicken = Menü")
                    + (mode() != 0 ? String::fromUTF8 ("  ·  (Stecken schaltet auf „Frei“)") : String()),
                getLocalBounds().reduced (12, 4).removeFromTop (14), Justification::centredLeft);
    if (! rackOn)
    {
        g.setColour (Theme::warn);
        g.drawText (String::fromUTF8 ("SPLIT-RACK IST AUS"), getLocalBounds().reduced (12, 4).removeFromTop (14), Justification::centredRight);
    }

    // Module: Eingang / Ausgang
    auto ioModule = [&] (Rectangle<float> b, const String& title, const Meter& m, bool isIn)
    {
        g.setColour (Theme::panelHi);
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (Theme::lineHi);
        g.drawRoundedRectangle (b, 8.0f, 1.2f);
        g.setColour (Theme::text);
        g.setFont (Fonts::title (20.0f));
        g.drawText (title, b.withHeight (30.0f), Justification::centred);
        // senkrechte Anzeige
        auto bar = b.reduced (34.0f, 34.0f).withTrimmedBottom (-12.0f);
        g.setColour (Theme::bgDeep);
        g.fillRoundedRectangle (bar, 3.0f);
        const float frac = jlimit (0.0f, 1.0f, (m.disp + 60.0f) / 66.0f);
        g.setColour (m.disp > 0.0f ? Theme::bad : m.disp > -6.0f ? Theme::warn : Colour (0xff3ecf6e));
        g.fillRoundedRectangle (bar.withTop (bar.getBottom() - bar.getHeight() * frac), 3.0f);
        g.setColour (m.clip ? Theme::bad : Theme::textDim);
        g.setFont (Fonts::body (11.0f));
        g.drawText (m.hold <= -99.0f ? String ("-inf") : String (m.hold, 1), b.removeFromBottom (18.0f), Justification::centred);
        const auto j = isIn ? outJack (kIn) : inJack (kOut);
        g.setColour (Theme::bgDeep);
        g.fillEllipse (Rectangle<float> (16, 16).withCentre (j));
        g.setColour (Theme::accent);
        g.drawEllipse (Rectangle<float> (16, 16).withCentre (j), 2.5f);
    };
    ioModule (inBox, "EINGANG", masterMeters[0], true);
    ioModule (outBox, "AUSGANG", masterMeters[1], false);

    // Spur-Module
    for (int l = 0; l < 3; ++l)
    {
        const auto b = laneBox[l];
        const auto col = laneCol (l);
        const bool on = real (splitLaneId (l, "on")) >= 0.5f;
        g.setColour (Theme::panelHi);
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (col.withAlpha (on ? 1.0f : 0.35f));
        g.drawRoundedRectangle (b, 8.0f, on ? 2.0f : 1.2f);
        auto in = b.reduced (12.0f, 8.0f);
        auto top = in.removeFromTop (24.0f);
        g.setColour (on ? col : Theme::textFaint);
        g.setFont (Fonts::title (21.0f));
        g.drawText (laneTitle (l) + (on ? String() : String ("  (AUS)")), top, Justification::centredLeft);
        bool anyClip = false;
        for (const auto& mt : laneMeters[(size_t) l]) anyClip = anyClip || mt.clip;
        g.setColour (anyClip ? Theme::bad : Theme::bgDeep);
        g.fillEllipse (Rectangle<float> (10, 10).withCentre ({ top.getRight() - 6.0f, top.getCentreY() }));
        String model = juce::String::fromUTF8 ("— kein NAM geladen —");
        if (auto* nb = proc.getSplit().getNam (l)) model = nb->getModelInfo().upToFirstOccurrenceOf ("  |", false, false);
        g.setColour (Theme::textDim);
        g.setFont (Fonts::body (12.5f));
        g.drawText (model, in.removeFromTop (18.0f), Justification::centredLeft, true);
        in.removeFromTop (4.0f);
        const float rowH = jmin (22.0f, in.getHeight() / 3.0f);
        drawMeter (g, in.removeFromTop (rowH), laneMeters[(size_t) l][0], "EIN", col);
        drawMeter (g, in.removeFromTop (rowH), laneMeters[(size_t) l][1], "NAM", col);
        drawMeter (g, in.removeFromTop (rowH), laneMeters[(size_t) l][2], "AUS", col);

        for (auto j : { inJack (l), outJack (l) })
        {
            g.setColour (Theme::bgDeep);
            g.fillEllipse (Rectangle<float> (16, 16).withCentre (j));
            g.setColour (col);
            g.drawEllipse (Rectangle<float> (16, 16).withCentre (j), 2.5f);
        }
    }

    // Kabel
    const auto cs = cables();
    for (int i = 0; i < (int) cs.size(); ++i)
    {
        const auto& c = cs[(size_t) i];
        const auto col = c.from == kIn ? Theme::accent : laneCol (c.from);
        auto path = cablePath (outJack (c.from), inJack (c.to));
        const float thick = c.to == kOut ? 4.0f : 2.0f + 2.5f * jlimit (0.0f, 2.0f, c.amount / 100.0f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.strokePath (path, PathStrokeType (thick + 3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (col.withAlpha (rackOn ? (i == hoverCable ? 1.0f : 0.85f) : 0.3f));
        g.strokePath (path, PathStrokeType (i == hoverCable ? thick + 1.5f : thick, PathStrokeType::curved, PathStrokeType::rounded));
        // Beschriftung (Menge) in der Kabelmitte, wenn nicht 100 % / 0 dB
        const bool special = c.to == kOut ? std::abs (c.amount) > 0.5f : std::abs (c.amount - 100.0f) > 0.5f;
        if (special && mode() == 0)
        {
            const auto mid = path.getPointAlongPath (path.getLength() * 0.5f);
            const String t = c.to == kOut ? String (c.amount, 0) + " dB" : String (c.amount, 0) + " %";
            auto tb = Rectangle<float> (48.0f, 16.0f).withCentre (mid);
            g.setColour (Theme::bgDeep.withAlpha (0.9f));
            g.fillRoundedRectangle (tb, 4.0f);
            g.setColour (Theme::text);
            g.setFont (Fonts::body (11.0f));
            g.drawText (t, tb, Justification::centred);
        }
    }
    if (dragFrom != -2)
    {
        auto path = cablePath (outJack (dragFrom), dragPos);
        g.setColour ((dragFrom == kIn ? Theme::accent : laneCol (dragFrom)).withAlpha (0.9f));
        g.strokePath (path, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }
}
} // namespace dtm
