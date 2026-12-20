#pragma once
#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>
#include <vector>
#include <map>

namespace dtm
{
constexpr int kNumSlots = 12;      // Bloecke in der Signalkette
constexpr int kParamsPerSlot = 16; // generische Parameter pro Block

enum class BlockType : int
{
    None = 0,
    Pickup, Gate, Compressor, Boost, Drive, Fuzz, Wah,
    NamPedal, NamAmp, NamCab,
    ParamEQ, GraphicEQ,
    Chorus, Flanger, Phaser, Tremolo, Rotary,
    Delay, Reverb, Volume, Plugin,
    Pitch, SlowGear, RingMod, Acoustic, Humanizer, MetalZone, PedalLab, MatchEQ, StudioFinish,
    IrLoader, // IR-Loader: bis zu 4 Boxen (offen/geschlossen, nah/fern)
    SpeakerBand, // Lautsprecher-Band: begrenzt alles auf den Bereich eines Gitarrenlautsprechers (ca. 70 Hz bis 6 kHz)
    ModernPre, // Modern-High-Gain-Vorstufe (Lila/Rot, Op-Amp-Nachbildung eines Roehren-Generators)
    Custom,   // eigener Effekt (.dtmeff)
    TitanZerre, // DTM Titan Zerre: eigener Verzerrer, Dreiband mit anschlagsabhaengiger Haerte, trocken
    Airwindows, // Airwindows-Effekt (MIT), Auswahl ueber die Varianten
    NamSet, // Regler-Set: mehrere NAM-Modelle in einer Datei (.dtmset), ein Regler blendet dazwischen
    Count
};

enum class Category { Utility, Dynamics, Drive, Amp, Cab, Nam, Filter, Modulation, Delay, Reverb, External, Pitch };

enum class PType { Float, Choice, Bool };

struct ParamSpec
{
    juce::String key;      // stabiler Schluessel (Presets)
    juce::String name;     // Anzeigename
    PType type = PType::Float;
    float min = 0, max = 1, def = 0;
    float centre = 0;      // >0: logarithmische Skalierung mit diesem Mittelwert
    juce::String unit;
    juce::StringArray choices;
    int decimals = 1;

    float toReal (float norm) const;
    float toNorm (float real) const;
    juce::String format (float real) const;
    int numChoices() const { return choices.size(); }
};

struct BlockInfo
{
    BlockType type = BlockType::None;
    juce::String id;          // stabile ID fuer Presets
    juce::String name;        // Anzeigename
    juce::String shortName;   // fuer Kachel
    Category category = Category::Utility;
    juce::String description;
    std::vector<ParamSpec> params;
    bool stereo = false;      // erzeugt Stereo
    bool hasFile = false;     // laedt Datei (IR / NAM / Plugin)

    int indexOf (const juce::String& key) const;
};

// Eintrag im "Block hinzufuegen"-Menue: Typ + Startwerte
struct BlockVariant
{
    juce::String menuName;
    BlockType type;
    std::map<juce::String, float> values; // reale Werte
};

class BlockRegistry
{
public:
    static const BlockRegistry& get();
    const BlockInfo& info (BlockType t) const;
    const BlockInfo* findById (const juce::String& id) const;
    const std::vector<BlockVariant>& variants() const { return variantList; }
    const std::vector<BlockInfo>& all() const { return infos; }

    static juce::Colour categoryColour (Category c);
    static juce::String categoryName (Category c);

private:
    BlockRegistry();
    std::vector<BlockInfo> infos;
    std::vector<BlockVariant> variantList;
};

inline juce::String slotParamId (int slot, int p) { return "s" + juce::String (slot) + "p" + juce::String (p); }
inline juce::String slotOnId (int slot) { return "s" + juce::String (slot) + "on"; }
} // namespace dtm
