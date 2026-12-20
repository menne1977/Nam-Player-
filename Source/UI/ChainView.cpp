#include "ChainView.h"
#include "../DSP/IrBank.h"

namespace dtm
{
// ================================================================== Icons
void drawBlockIcon (juce::Graphics& g, juce::Rectangle<float> r, BlockType t, juce::Colour c)
{
    using namespace juce;
    const auto& info = BlockRegistry::get().info (t);
    g.setColour (c);
    const float s = jmin (r.getWidth(), r.getHeight());
    auto b = r.withSizeKeepingCentre (s, s);
    PathStrokeType st (jmax (1.6f, s * 0.06f), PathStrokeType::curved, PathStrokeType::rounded);
    Path p;
    switch (info.category)
    {
        case Category::Amp:
        {
            auto body = b.reduced (s * 0.08f, s * 0.22f);
            g.drawRoundedRectangle (body, s * 0.06f, st.getStrokeThickness());
            auto panel = body.removeFromTop (body.getHeight() * 0.38f).reduced (s * 0.06f, s * 0.04f);
            for (int i = 0; i < 5; ++i)
                g.fillEllipse (Rectangle<float> (s * 0.075f, s * 0.075f).withCentre ({ panel.getX() + panel.getWidth() * (0.1f + 0.2f * i), panel.getCentreY() }));
            g.drawLine (body.getX() + s * 0.06f, body.getCentreY() + s * 0.05f, body.getRight() - s * 0.06f, body.getCentreY() + s * 0.05f, 1.0f);
            break;
        }
        case Category::Cab:
        {
            auto body = b.reduced (s * 0.14f);
            g.drawRoundedRectangle (body, s * 0.05f, st.getStrokeThickness());
            for (int i = 0; i < 2; ++i)
                for (int j = 0; j < 2; ++j)
                {
                    auto cc = Rectangle<float> (body.getWidth() * 0.36f, body.getWidth() * 0.36f)
                                  .withCentre ({ body.getX() + body.getWidth() * (0.28f + 0.44f * i), body.getY() + body.getHeight() * (0.28f + 0.44f * j) });
                    g.drawEllipse (cc, 1.2f);
                    g.fillEllipse (cc.reduced (cc.getWidth() * 0.36f));
                }
            break;
        }
        case Category::Drive:
        {
            auto body = b.reduced (s * 0.2f, s * 0.1f);
            g.drawRoundedRectangle (body, s * 0.06f, st.getStrokeThickness());
            g.fillEllipse (Rectangle<float> (s * 0.16f, s * 0.16f).withCentre ({ body.getCentreX(), body.getBottom() - s * 0.2f }));
            for (int i = 0; i < 2; ++i)
                g.drawEllipse (Rectangle<float> (s * 0.14f, s * 0.14f).withCentre ({ body.getX() + body.getWidth() * (0.3f + 0.4f * i), body.getY() + s * 0.18f }), 1.2f);
            break;
        }
        case Category::Dynamics:
        {
            p.startNewSubPath (b.getX() + s * 0.12f, b.getBottom() - s * 0.2f);
            p.lineTo (b.getCentreX(), b.getCentreY() - s * 0.05f);
            p.lineTo (b.getRight() - s * 0.12f, b.getCentreY() - s * 0.18f);
            g.strokePath (p, st);
            g.drawLine (b.getX() + s * 0.12f, b.getY() + s * 0.2f, b.getX() + s * 0.12f, b.getBottom() - s * 0.12f, 1.0f);
            g.drawLine (b.getX() + s * 0.12f, b.getBottom() - s * 0.12f, b.getRight() - s * 0.1f, b.getBottom() - s * 0.12f, 1.0f);
            break;
        }
        case Category::Modulation:
        {
            p.startNewSubPath (b.getX() + s * 0.08f, b.getCentreY());
            for (int i = 1; i <= 40; ++i)
            {
                const float x = b.getX() + s * 0.08f + (s * 0.84f) * i / 40.0f;
                p.lineTo (x, b.getCentreY() - s * 0.25f * std::sin ((float) i / 40.0f * MathConstants<float>::twoPi * 1.5f));
            }
            g.strokePath (p, st);
            break;
        }
        case Category::Delay:
        {
            for (int i = 0; i < 5; ++i)
            {
                const float hh = s * 0.6f * std::pow (0.7f, (float) i);
                const float x = b.getX() + s * (0.15f + 0.17f * i);
                g.fillRoundedRectangle (Rectangle<float> (s * 0.09f, hh).withCentre ({ x, b.getCentreY() }), 2.0f);
            }
            break;
        }
        case Category::Reverb:
        {
            for (int i = 0; i < 4; ++i)
            {
                Path a;
                const float rr = s * (0.12f + 0.11f * i);
                a.addCentredArc (b.getX() + s * 0.2f, b.getCentreY(), rr, rr, 0.0f, 0.5f, MathConstants<float>::pi - 0.5f, true);
                g.setColour (c.withAlpha (1.0f - 0.2f * i));
                g.strokePath (a, st);
            }
            break;
        }
        case Category::Filter:
        {
            p.startNewSubPath (b.getX() + s * 0.08f, b.getBottom() - s * 0.25f);
            p.quadraticTo (b.getCentreX() - s * 0.1f, b.getBottom() - s * 0.25f, b.getCentreX(), b.getY() + s * 0.2f);
            p.quadraticTo (b.getCentreX() + s * 0.1f, b.getBottom() - s * 0.25f, b.getRight() - s * 0.08f, b.getBottom() - s * 0.25f);
            g.strokePath (p, st);
            break;
        }
        case Category::Nam:
        {
            Point<float> pts[] = { { 0.2f, 0.3f }, { 0.2f, 0.7f }, { 0.5f, 0.2f }, { 0.5f, 0.5f }, { 0.5f, 0.8f }, { 0.8f, 0.5f } };
            auto P = [&] (int i) { return Point<float> (b.getX() + b.getWidth() * pts[i].x, b.getY() + b.getHeight() * pts[i].y); };
            g.setColour (c.withAlpha (0.6f));
            for (int i = 0; i < 2; ++i) for (int j = 2; j < 5; ++j) g.drawLine ({ P (i), P (j) }, 1.0f);
            for (int j = 2; j < 5; ++j) g.drawLine ({ P (j), P (5) }, 1.0f);
            g.setColour (c);
            for (int i = 0; i < 6; ++i) g.fillEllipse (Rectangle<float> (s * 0.12f, s * 0.12f).withCentre (P (i)));
            break;
        }
        case Category::External:
        {
            auto body = b.reduced (s * 0.18f);
            g.drawRoundedRectangle (body, s * 0.06f, st.getStrokeThickness());
            g.drawLine (body.getCentreX(), body.getY() - s * 0.08f, body.getCentreX(), body.getY() + s * 0.12f, 2.0f);
            g.drawLine (body.getCentreX(), body.getBottom() - s * 0.12f, body.getCentreX(), body.getBottom() + s * 0.08f, 2.0f);
            g.setFont (Fonts::title (s * 0.3f));
            g.drawText ("FX", body, Justification::centred);
            break;
        }
        case Category::Pitch:
        {
            // zwei Pfeile (hoch/runter) + Note
            auto lft = b.reduced (s * 0.2f).withWidth (s * 0.25f);
            Path ar;
            ar.addArrow ({ lft.getCentreX(), lft.getBottom(), lft.getCentreX(), lft.getY() }, s * 0.05f, s * 0.2f, s * 0.15f);
            ar.addArrow ({ lft.getCentreX() + s * 0.3f, lft.getY(), lft.getCentreX() + s * 0.3f, lft.getBottom() }, s * 0.05f, s * 0.2f, s * 0.15f);
            g.fillPath (ar);
            g.fillEllipse (Rectangle<float> (s * 0.16f, s * 0.12f).withCentre ({ b.getRight() - s * 0.25f, b.getBottom() - s * 0.28f }));
            g.drawLine (b.getRight() - s * 0.18f, b.getBottom() - s * 0.28f, b.getRight() - s * 0.18f, b.getY() + s * 0.2f, 2.0f);
            break;
        }
        case Category::Utility:
        default:
        {
            if (t == BlockType::Pickup)
            {
                auto body = b.reduced (s * 0.1f, s * 0.32f);
                g.drawRoundedRectangle (body, s * 0.08f, st.getStrokeThickness());
                for (int i = 0; i < 6; ++i)
                    g.fillEllipse (Rectangle<float> (s * 0.07f, s * 0.07f).withCentre ({ body.getX() + body.getWidth() * (0.12f + 0.152f * i), body.getCentreY() }));
            }
            else
            {
                p.startNewSubPath (b.getX() + s * 0.15f, b.getBottom() - s * 0.2f);
                p.lineTo (b.getRight() - s * 0.15f, b.getY() + s * 0.2f);
                p.lineTo (b.getRight() - s * 0.15f, b.getBottom() - s * 0.2f);
                p.closeSubPath();
                g.strokePath (p, st);
            }
            break;
        }
    }
}

juce::String blockSubtitle (TitanProcessor& p, int slot)
{
    const auto t = p.getSlotType (slot);
    if (t == BlockType::None) return {};
    const auto& info = BlockRegistry::get().info (t);
    auto val = [&] (int i) { return info.params[(size_t) i].toReal (p.getSlotParam (slot, i)->getValue()); };
    auto choice = [&] (int i) { return info.params[(size_t) i].format (val (i)); };
    switch (t)
    {
        case BlockType::IrLoader: if (auto* b = p.getSlotBlock (slot)) return b->getStatusText(); return "leer";
        case BlockType::NamPedal: case BlockType::NamAmp: case BlockType::NamCab: case BlockType::NamSet: case BlockType::Plugin: case BlockType::Custom: case BlockType::Airwindows:
            if (auto* b = p.getSlotBlock (slot))
                return b->isResourceLoaded() ? b->getStatusText().upToFirstOccurrenceOf ("  |", false, false) : juce::String ("leer");
            return {};
        case BlockType::Drive: return choice (0);
        case BlockType::Fuzz: return choice (0);
        case BlockType::Boost: return choice (0);
        case BlockType::Compressor: return choice (0);
        case BlockType::Wah: return choice (0);
        case BlockType::Delay: return choice (0) + " " + juce::String ((int) val (1)) + "ms";
        case BlockType::Reverb: return choice (0);
        case BlockType::Chorus: return choice (0);
        case BlockType::Phaser: return choice (0);
        case BlockType::Tremolo: return choice (0);
        case BlockType::Pickup: return juce::String (val (3), 1) + " m Kabel";
        case BlockType::Gate: return juce::String ((int) val (0)) + " dB";
        case BlockType::Volume: return choice (0);
        case BlockType::SpeakerBand: return juce::String ((int) val (0)) + " – " + juce::String (val (1) / 1000.0f, 1) + " kHz";
        case BlockType::Pitch: return choice (0);
        case BlockType::SlowGear: return juce::String ((int) val (1)) + " ms";
        case BlockType::RingMod: return juce::String ((int) val (0)) + " Hz";
        case BlockType::Acoustic: return choice (0);
        case BlockType::Humanizer: return choice (0) + juce::String::fromUTF8 (" → ") + choice (1);
        case BlockType::StudioFinish: return choice (1).upToFirstOccurrenceOf (" (", false, false) + " · Mix " + juce::String ((int) val (0)) + " %";
        case BlockType::MatchEQ: if (auto* b = p.getSlotBlock (slot)) { auto s = b->getStatusText(); if (s.isNotEmpty()) return s; } return "leer";
        case BlockType::MetalZone: return "Dist " + juce::String (val (0), 1);
        case BlockType::ModernPre: return choice (0).upToFirstOccurrenceOf (" (", false, false) + " " + juce::String (val (1), 1);
        case BlockType::PedalLab: return choice (0).upToFirstOccurrenceOf (" ", false, false) + " / " + choice (2).upToFirstOccurrenceOf (" ", false, false);
        default: return BlockRegistry::categoryName (info.category);
    }
}

// ================================================================== SlotTile
SlotTile::SlotTile (TitanProcessor& p, ChainView& o, int s) : proc (p), owner (o), slot (s) {}

juce::Rectangle<float> SlotTile::ledArea() const
{
    return { (float) getWidth() - 24.0f, (float) getHeight() - 24.0f, 18.0f, 18.0f };
}

void SlotTile::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    const auto t = proc.getSlotType (slot);
    const bool over = isMouseOver (true);

    if (t == BlockType::None)
    {
        Path dash;
        dash.addRoundedRectangle (r.reduced (6.0f, 14.0f), 8.0f);
        float d[] = { 5.0f, 4.0f };
        Path out;
        PathStrokeType (1.2f).createDashedStroke (out, dash, d, 2);
        g.setColour (dragOver ? Theme::accent : (over ? Theme::lineHi.brighter (0.3f) : Theme::lineHi));
        g.fillPath (out);
        if (selected)
        {
            g.setColour (Theme::accent.withAlpha (0.7f));
            g.drawRoundedRectangle (r.reduced (4.0f, 12.0f), 9.0f, 1.5f);
        }
        g.setColour (over ? Theme::text : Theme::textFaint);
        g.setFont (Fonts::title (26.0f));
        g.drawText ("+", r, Justification::centred);
        return;
    }

    const auto& info = BlockRegistry::get().info (t);
    const auto col = BlockRegistry::categoryColour (info.category);
    const bool on = proc.isSlotOn (slot);

    // Schatten + Koerper
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0, 3), 9.0f);
    ColourGradient body (Theme::panelHi.brighter (0.04f), r.getX(), r.getY(), Theme::panelLo, r.getX(), r.getBottom(), false);
    g.setGradientFill (body);
    g.fillRoundedRectangle (r, 9.0f);

    // Kategorie-Farbband oben
    auto band = r.withHeight (5.0f).reduced (8.0f, 0).translated (0, 1);
    g.setColour (on ? col : col.withAlpha (0.25f));
    g.fillRoundedRectangle (band, 2.5f);

    // Rahmen
    if (selected)
    {
        g.setColour (col.withAlpha (0.25f));
        g.drawRoundedRectangle (r.expanded (1.5f), 10.0f, 4.0f);
        g.setColour (col);
        g.drawRoundedRectangle (r, 9.0f, 2.0f);
    }
    else
    {
        g.setColour (dragOver ? Theme::accent : (over ? Theme::lineHi : Theme::line));
        g.drawRoundedRectangle (r, 9.0f, 1.0f);
    }

    // Icon
    auto iconArea = r.withTrimmedTop (14).withHeight (r.getHeight() * 0.42f).reduced (16, 0);
    drawBlockIcon (g, iconArea, t, on ? col : col.withAlpha (0.35f));

    // Text
    auto textArea = r.withTrimmedTop (14 + r.getHeight() * 0.44f).reduced (6, 0);
    g.setColour (on ? Theme::text : Theme::textFaint);
    g.setFont (Fonts::title (16.0f));
    g.drawFittedText (info.shortName, textArea.removeFromTop (18).toNearestInt(), Justification::centred, 1);
    g.setColour (on ? Theme::textDim : Theme::textFaint);
    g.setFont (Fonts::label (13.0f));
    g.drawFittedText (blockSubtitle (proc, slot), textArea.removeFromTop (30).toNearestInt(), Justification::centredTop, 2, 0.85f);

    // Schalt-LED
    auto led = ledArea();
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillEllipse (led.reduced (2.0f));
    if (on)
    {
        g.setColour (col.withAlpha (0.35f));
        g.fillEllipse (led.expanded (2.0f));
        g.setColour (col.brighter (0.3f));
        g.fillEllipse (led.reduced (4.0f));
    }
    else
    {
        g.setColour (Theme::line);
        g.drawEllipse (led.reduced (4.0f), 1.5f);
    }
    // MIDI-Zuordnung / Learn
    const int onIdx = proc.getSlotOnParam (slot)->getParameterIndex();
    const int cc = proc.getMidi().getCCForParam (onIdx);
    if (proc.getMidi().getLearnParam() == onIdx)
    {
        g.setColour (Theme::accent);
        g.drawRoundedRectangle (r.reduced (3.0f), 8.0f, 2.0f);
        g.setFont (Fonts::label (12.0f));
        g.drawText ("LEARN", Rectangle<float> (r.getRight() - 50, r.getY() + 8, 44, 14), Justification::centredRight);
    }
    else if (cc >= 0)
    {
        g.setColour (Theme::accent.withAlpha (0.8f));
        g.setFont (Fonts::label (11.0f));
        g.drawText ("CC" + String (cc), Rectangle<float> (r.getRight() - 44, r.getY() + 8, 38, 14), Justification::centredRight);
    }
    // Platznummer
    g.setColour (Theme::textFaint);
    g.setFont (Fonts::label (12.0f));
    g.drawText (String (slot + 1), Rectangle<float> (r.getX() + 6, r.getBottom() - 20, 20, 16), Justification::centredLeft);
}

void SlotTile::mouseDown (const juce::MouseEvent& e)
{
    dragging = false;
    if (e.mods.isPopupMenu())
    {
        owner.select (slot);
        owner.showContextMenu (slot, this);
        return;
    }
    if (proc.getSlotType (slot) != BlockType::None && ledArea().expanded (4).contains (e.position))
    {
        proc.setSlotOn (slot, ! proc.isSlotOn (slot));
        owner.refresh();
        return;
    }
    owner.select (slot);
}

void SlotTile::mouseDrag (const juce::MouseEvent& e)
{
    if (proc.getSlotType (slot) == BlockType::None || e.mods.isPopupMenu()) return;
    if (! dragging && e.getDistanceFromDragStart() > 8)
    {
        dragging = true;
        if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this))
        {
            auto img = createComponentSnapshot (getLocalBounds()).convertedToFormat (juce::Image::ARGB);
            img.multiplyAllAlphas (0.75f);
            c->startDragging (juce::var (slot), this, juce::ScaledImage (img), true);
        }
    }
}

void SlotTile::mouseUp (const juce::MouseEvent& e)
{
    if (! dragging && ! e.mods.isPopupMenu() && proc.getSlotType (slot) == BlockType::None && e.mouseWasClicked())
        owner.showAddMenu (slot, this);
    dragging = false;
}

void SlotTile::mouseDoubleClick (const juce::MouseEvent&)
{
    if (proc.getSlotType (slot) != BlockType::None)
    {
        proc.setSlotOn (slot, ! proc.isSlotOn (slot));
        owner.refresh();
    }
}

void SlotTile::itemDropped (const SourceDetails& d)
{
    dragOver = false;
    const int from = (int) d.description;
    if (from != slot)
    {
        proc.moveSlot (from, slot);
        owner.select (slot);
    }
    owner.refresh();
}

// ================================================================== ChainView
ChainView::ChainView (TitanProcessor& p) : proc (p)
{
    for (int i = 0; i < kNumSlots; ++i)
    {
        auto* t = tiles.add (new SlotTile (proc, *this, i));
        t->setTooltip (juce::String::fromUTF8 ("Klick: auswählen  |  Doppelklick / LED: an/aus  |  Ziehen: verschieben  |  Rechtsklick: Menü"));
        addAndMakeVisible (t);
    }
    setSelected (0);
}

juce::PopupMenu ChainView::buildVariantMenu (int idOffset)
{
    juce::PopupMenu root;
    const Category order[] = { Category::Dynamics, Category::Drive, Category::Amp, Category::Cab, Category::Nam, Category::Filter,
                               Category::Modulation, Category::Pitch, Category::Delay, Category::Reverb, Category::Utility, Category::External };
    const auto& vars = BlockRegistry::get().variants();
    for (auto cat : order)
    {
        juce::PopupMenu sub;
        for (size_t i = 0; i < vars.size(); ++i)
            if (vars[i].type != BlockType::Airwindows && BlockRegistry::get().info (vars[i].type).category == cat)
                sub.addItem (idOffset + (int) i, vars[i].menuName);
        if (sub.getNumItems() > 0)
        {
            juce::PopupMenu::Item item (BlockRegistry::categoryName (cat));
            item.subMenu = std::make_unique<juce::PopupMenu> (sub);
            item.colour = BlockRegistry::categoryColour (cat);
            root.addItem (std::move (item));
        }
    }
    // Airwindows: eigene Untermenues je Gruppe ("Gruppe/Name")
    {
        juce::StringArray groups;
        for (const auto& v : vars)
            if (v.type == BlockType::Airwindows) groups.addIfNotAlreadyThere (v.menuName.upToFirstOccurrenceOf ("/", false, false));
        if (! groups.isEmpty())
        {
            juce::PopupMenu aw;
            for (const auto& g : groups)
            {
                juce::PopupMenu gm;
                for (size_t i = 0; i < vars.size(); ++i)
                    if (vars[i].type == BlockType::Airwindows && vars[i].menuName.startsWith (g + "/"))
                        gm.addItem (idOffset + (int) i, vars[i].menuName.fromFirstOccurrenceOf ("/", false, false));
                aw.addSubMenu (g, gm);
            }
            juce::PopupMenu::Item item ("Airwindows (" + juce::String ((int) std::count_if (vars.begin(), vars.end(), [] (const BlockVariant& v) { return v.type == BlockType::Airwindows; })) + ")");
            item.subMenu = std::make_unique<juce::PopupMenu> (aw);
            item.colour = BlockRegistry::categoryColour (Category::Filter);
            root.addItem (std::move (item));
        }
    }
    return root;
}

void ChainView::showAddMenu (int slot, juce::Component* target)
{
    auto m = buildVariantMenu (1);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target).withMinimumWidth (200),
                     [this, slot] (int r)
                     {
                         if (r <= 0) return;
                         proc.setSlotVariant (slot, BlockRegistry::get().variants()[(size_t) (r - 1)]);
                         select (slot);
                         refresh();
                     });
}

void ChainView::showContextMenu (int slot, juce::Component* target)
{
    const bool empty = proc.getSlotType (slot) == BlockType::None;
    juce::PopupMenu m;
    if (! empty)
    {
        m.addItem (1, proc.isSlotOn (slot) ? "Ausschalten" : "Einschalten");
        const int onIdx = proc.getSlotOnParam (slot)->getParameterIndex();
        const int cc = proc.getMidi().getCCForParam (onIdx);
        m.addItem (7, juce::String::fromUTF8 ("MIDI-Learn: An/Aus per Fußschalter") + (cc >= 0 ? juce::String ("  (CC ") + juce::String (cc) + ")" : juce::String()));
        if (cc >= 0) m.addItem (8, "MIDI-Zuordnung An/Aus entfernen");
        m.addSeparator();
    }
    m.addSubMenu (empty ? "Block einsetzen" : "Block ersetzen", buildVariantMenu (1000));
    if (! empty)
    {
        m.addItem (2, "Nach links schieben", slot > 0);
        m.addItem (3, "Nach rechts schieben", slot < kNumSlots - 1);
        m.addSeparator();
        m.addItem (5, "Kopieren");
    }
    m.addItem (6, juce::String::fromUTF8 ("Einfügen"), clipboard.isValid());
    if (! empty)
    {
        m.addSeparator();
        m.addItem (4, "Entfernen");
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target).withMinimumWidth (190),
                     [this, slot] (int r)
                     {
                         if (r <= 0) return;
                         if (r >= 1000) { proc.setSlotVariant (slot, BlockRegistry::get().variants()[(size_t) (r - 1000)]); select (slot); }
                         else if (r == 1) proc.setSlotOn (slot, ! proc.isSlotOn (slot));
                         else if (r == 2) { proc.moveSlot (slot, slot - 1); select (slot - 1); }
                         else if (r == 3) { proc.moveSlot (slot, slot + 1); select (slot + 1); }
                         else if (r == 4) proc.clearSlot (slot);
                         else if (r == 5) clipboard = proc.getSlotTree (slot);
                         else if (r == 6) { proc.setSlotFromTree (slot, clipboard); select (slot); }
                         else if (r == 7) proc.getMidi().startLearn (proc.getSlotOnParam (slot)->getParameterIndex());
                         else if (r == 8) proc.getMidi().clearParam (proc.getSlotOnParam (slot)->getParameterIndex());
                         refresh();
                     });
}

void ChainView::setSelected (int slot)
{
    selected = juce::jlimit (0, kNumSlots - 1, slot);
    for (int i = 0; i < tiles.size(); ++i) tiles[i]->selected = (i == selected);
    repaint();
    for (auto* t : tiles) t->repaint();
}

void ChainView::refresh()
{
    for (auto* t : tiles) t->repaint();
    repaint();
}

void ChainView::resized()
{
    auto r = getLocalBounds().reduced (12, 0);
    const int jack = 34;
    inJack = r.removeFromLeft (jack).toFloat();
    outJack = r.removeFromRight (jack).toFloat();
    const int gap = 6;
    const int tw = (r.getWidth() - gap * (kNumSlots - 1)) / kNumSlots;
    const int th = juce::jmin (150, r.getHeight() - 36);
    const int y = r.getCentreY() - th / 2;
    for (int i = 0; i < kNumSlots; ++i)
        tiles[i]->setBounds (r.getX() + i * (tw + gap), y, tw, th);
}

void ChainView::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    ColourGradient bg (Theme::bgDeep, 0, 0, Theme::bg, 0, r.getBottom(), false);
    g.setGradientFill (bg);
    if (drawSkinArea (g, *this, SkinImages::chain)) g.setOpacity (SkinImages::panelOpacity * 0.6f);
    g.fillRect (r);
    g.setOpacity (1.0f);
    // feines Raster
    g.setColour (Colours::white.withAlpha (0.018f));
    for (float x = 0; x < r.getWidth(); x += 24) g.drawVerticalLine ((int) x, 0, r.getBottom());
    for (float y = 0; y < r.getHeight(); y += 24) g.drawHorizontalLine ((int) y, 0, r.getRight());

    // Signalleitung
    const float cy = r.getCentreY();
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (inJack.getCentreX(), cy - 3.5f, outJack.getCentreX() - inJack.getCentreX(), 7.0f, 3.5f);
    // aktiver Signalweg in Farben der Bloecke
    float x0 = inJack.getCentreX();
    for (int i = 0; i <= kNumSlots; ++i)
    {
        const float x1 = i < kNumSlots ? (float) tiles[i]->getX() : outJack.getCentreX();
        g.setColour (Theme::lineHi);
        g.fillRect (x0, cy - 1.5f, x1 - x0, 3.0f);
        if (i < kNumSlots) x0 = (float) tiles[i]->getRight();
    }
    // Buchsen
    auto drawJack = [&] (Rectangle<float> a, const String& label)
    {
        auto c = Rectangle<float> (26, 26).withCentre ({ a.getCentreX(), cy });
        g.setColour (Colour (0xff2b2f35));
        g.fillEllipse (c);
        g.setColour (Colour (0xff8a929b));
        g.drawEllipse (c, 2.0f);
        g.setColour (Colours::black);
        g.fillEllipse (c.reduced (8));
        g.setColour (Theme::textDim);
        g.setFont (Fonts::label (13.0f));
        g.drawText (label, Rectangle<float> (a.getX() - 6, cy + 16, a.getWidth() + 12, 16), Justification::centred);
    };
    drawJack (inJack, "IN");
    drawJack (outJack, "OUT");

    // Split-Rack: Markierung an der Stelle, an der sich die Kette in die 3 NAM-Spuren teilt
    if (proc.getSplit().isOn() && ! tiles.isEmpty())
    {
        const int k = proc.getSplit().getPosition();
        float x;
        if (k <= 0) x = (float) tiles[0]->getX() - 4.0f;
        else if (k >= kNumSlots) x = (float) tiles[kNumSlots - 1]->getRight() + 4.0f;
        else x = ((float) tiles[k - 1]->getRight() + (float) tiles[k]->getX()) * 0.5f;
        const auto c = BlockRegistry::categoryColour (Category::Nam);
        g.setColour (c);
        g.fillRoundedRectangle (x - 2.5f, 14.0f, 5.0f, r.getHeight() - 28.0f, 2.5f);
        g.setFont (Fonts::label (13.0f));
        g.drawText ("SPLIT", Rectangle<float> (x - 30, 0, 60, 14), Justification::centred);
    }
}
} // namespace dtm
