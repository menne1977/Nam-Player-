#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

namespace dtm
{
void drawBlockIcon (juce::Graphics& g, juce::Rectangle<float> r, BlockType t, juce::Colour c);
juce::String blockSubtitle (TitanProcessor& p, int slot);

class ChainView;

class SlotTile : public juce::Component, public juce::DragAndDropTarget, public juce::SettableTooltipClient
{
public:
    SlotTile (TitanProcessor& p, ChainView& owner, int slot);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    bool isInterestedInDragSource (const SourceDetails&) override { return true; }
    void itemDragEnter (const SourceDetails&) override { dragOver = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { dragOver = false; repaint(); }
    void itemDropped (const SourceDetails&) override;

    bool selected = false;
private:
    juce::Rectangle<float> ledArea() const;
    TitanProcessor& proc;
    ChainView& owner;
    const int slot;
    bool dragOver = false, dragging = false;
};

class ChainView : public juce::Component
{
public:
    explicit ChainView (TitanProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    void setSelected (int slot);
    int getSelected() const { return selected; }

    void showAddMenu (int slot, juce::Component* target);
    void showContextMenu (int slot, juce::Component* target);
    void select (int slot) { setSelected (slot); if (onSelect) onSelect (slot); }

    std::function<void (int)> onSelect;
    static juce::PopupMenu buildVariantMenu (int idOffset);

private:
    TitanProcessor& proc;
    juce::OwnedArray<SlotTile> tiles;
    int selected = 0;
    juce::ValueTree clipboard;
    juce::Rectangle<float> inJack, outJack;
};
} // namespace dtm
