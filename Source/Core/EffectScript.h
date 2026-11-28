#pragma once
// Eigene Effekte im Format .dtmeff (JSON): Name, bis zu 8 Regler und eine Kette aus Bausteinen.
// Werte der Bausteine koennen Zahlen oder Formeln sein, z. B. "logmap(tone, 0, 10, 800, 6000)".
#include <juce_core/juce_core.h>
#include "BlockRegistry.h"
#include <vector>
#include <map>

namespace dtm
{
// ------------------------------------------------------------ kompilierte Formel
class Expr
{
public:
    Expr() = default;
    explicit Expr (float constant) { setConstant (constant); }
    void setConstant (float v);
    // Uebersetzt eine Formel. vars: erlaubte Variablennamen (Index = Position im Werte-Array)
    bool compile (const juce::String& text, const juce::StringArray& vars, juce::String& error);
    float eval (const float* vars) const noexcept { return root < 0 ? 0.0f : evalNode (root, vars); }
    bool isConstant() const noexcept { return constant; }
    bool usesVariables() const noexcept { return ! constant; }

    enum Op : int { Num, Var, Neg, Add, Sub, Mul, Div, Pow, Fn };
    enum Func : int { FMin, FMax, FClamp, FPow, FExp, FLog, FLog10, FSqrt, FAbs, FMap, FLogMap, FDb, FSin, FCos };
    struct Node { int op = Num; float value = 0; int var = 0, fn = 0; int arg[5] { -1, -1, -1, -1, -1 }; int nargs = 0; };

private:
    float evalNode (int i, const float* vars) const noexcept;
    std::vector<Node> nodes;
    int root = -1;
    bool constant = true;
    friend struct ExprParser;
};

// ------------------------------------------------------------ Beschreibung eines Effekts
struct EffectParamDef
{
    juce::String id;
    ParamSpec spec;   // Anzeige, Bereich, Standard (key = "p1".."p8")
};

struct EffectNodeDef
{
    juce::String type;                     // gain, filter, shaper, compressor, gate, delay, modulation, autowah, pitch, crush
    juce::String mode;                     // Unterart (Filtertyp, Kennlinie, Modulationsart, Wellenform)
    juce::String wave;
    std::map<juce::String, Expr> args;     // Zahlen/Formeln
    float get (const juce::String& k, const float* vars, float def) const noexcept
    {
        auto it = args.find (k);
        return it == args.end() ? def : it->second.eval (vars);
    }
};

struct EffectDef
{
    int version = 1;
    juce::String name, author, description, category;
    std::vector<EffectParamDef> params;    // max. 8
    std::vector<EffectNodeDef> chain;      // max. 24
    juce::StringArray variables;           // Param-IDs + exp1, exp2, bpm

    static constexpr int maxParams = 8;
    static constexpr int maxNodes = 24;
};

// Liest eine .dtmeff-Datei. Fehlertexte sind fuer Musiker verstaendlich (deutsch, mit Stelle).
bool parseEffect (const juce::String& jsonText, EffectDef& out, juce::String& error);
bool loadEffectFile (const juce::File& f, EffectDef& out, juce::String& error);

// Liste der bekannten Bausteine (fuer Anleitung/Fehlermeldungen)
const juce::StringArray& effectNodeTypes();
} // namespace dtm
