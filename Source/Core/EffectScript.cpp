#include "EffectScript.h"
#include <cmath>

namespace dtm
{
// ================================================================== Formeln
void Expr::setConstant (float v)
{
    nodes.clear();
    Node n; n.op = Num; n.value = v;
    nodes.push_back (n);
    root = 0;
    constant = true;
}

namespace
{
struct FuncInfo { const char* name; int fn; int nargs; };
const FuncInfo kFuncs[] = {
    { "min", Expr::FMin, 2 }, { "max", Expr::FMax, 2 }, { "clamp", Expr::FClamp, 3 }, { "pow", Expr::FPow, 2 },
    { "exp", Expr::FExp, 1 }, { "log", Expr::FLog, 1 }, { "log10", Expr::FLog10, 1 }, { "sqrt", Expr::FSqrt, 1 },
    { "abs", Expr::FAbs, 1 }, { "map", Expr::FMap, 5 }, { "logmap", Expr::FLogMap, 5 }, { "db", Expr::FDb, 1 },
    { "sin", Expr::FSin, 1 }, { "cos", Expr::FCos, 1 },
};
}

struct ExprParser
{
    Expr& e;
    const juce::String& s;
    const juce::StringArray& vars;
    int pos = 0;
    juce::String err;

    juce::juce_wchar peek() { skip(); return pos < s.length() ? s[pos] : 0; }
    void skip() { while (pos < s.length() && juce::CharacterFunctions::isWhitespace (s[pos])) ++pos; }
    int add (const Expr::Node& n) { e.nodes.push_back (n); return (int) e.nodes.size() - 1; }
    int fail (const juce::String& m) { if (err.isEmpty()) err = m; return -1; }

    int parseExpr()  // + -
    {
        int a = parseTerm();
        while (a >= 0)
        {
            const auto c = peek();
            if (c != '+' && c != '-') break;
            ++pos;
            const int b = parseTerm();
            if (b < 0) return -1;
            Expr::Node n; n.op = c == '+' ? Expr::Add : Expr::Sub; n.arg[0] = a; n.arg[1] = b; n.nargs = 2;
            a = add (n);
        }
        return a;
    }
    int parseTerm()  // * /
    {
        int a = parseUnary();
        while (a >= 0)
        {
            const auto c = peek();
            if (c != '*' && c != '/') break;
            ++pos;
            const int b = parseUnary();
            if (b < 0) return -1;
            Expr::Node n; n.op = c == '*' ? Expr::Mul : Expr::Div; n.arg[0] = a; n.arg[1] = b; n.nargs = 2;
            a = add (n);
        }
        return a;
    }
    int parseUnary()
    {
        if (peek() == '-')
        {
            ++pos;
            const int a = parseUnary();
            if (a < 0) return -1;
            Expr::Node n; n.op = Expr::Neg; n.arg[0] = a; n.nargs = 1;
            return add (n);
        }
        if (peek() == '+') { ++pos; return parseUnary(); }
        return parsePow();
    }
    int parsePow()  // ^ (rechtsassoziativ)
    {
        int a = parseAtom();
        if (a >= 0 && peek() == '^')
        {
            ++pos;
            const int b = parseUnary();
            if (b < 0) return -1;
            Expr::Node n; n.op = Expr::Pow; n.arg[0] = a; n.arg[1] = b; n.nargs = 2;
            a = add (n);
        }
        return a;
    }
    int parseAtom()
    {
        const auto c = peek();
        if (c == '(')
        {
            ++pos;
            const int a = parseExpr();
            if (a < 0) return -1;
            if (peek() != ')') return fail ("Klammer ')' fehlt");
            ++pos;
            return a;
        }
        if (juce::CharacterFunctions::isDigit (c) || c == '.')
        {
            const int start = pos;
            while (pos < s.length() && (juce::CharacterFunctions::isDigit (s[pos]) || s[pos] == '.')) ++pos;
            if (pos < s.length() && (s[pos] == 'e' || s[pos] == 'E'))
            {
                ++pos;
                if (pos < s.length() && (s[pos] == '-' || s[pos] == '+')) ++pos;
                while (pos < s.length() && juce::CharacterFunctions::isDigit (s[pos])) ++pos;
            }
            Expr::Node n; n.op = Expr::Num; n.value = (float) s.substring (start, pos).getDoubleValue();
            return add (n);
        }
        if (juce::CharacterFunctions::isLetter (c) || c == '_')
        {
            const int start = pos;
            while (pos < s.length() && (juce::CharacterFunctions::isLetterOrDigit (s[pos]) || s[pos] == '_')) ++pos;
            const auto name = s.substring (start, pos);
            if (peek() == '(')
            {
                ++pos;
                const FuncInfo* fi = nullptr;
                for (auto& f : kFuncs) if (name == f.name) fi = &f;
                if (fi == nullptr) return fail ("unbekannte Funktion '" + name + "'");
                Expr::Node n; n.op = Expr::Fn; n.fn = fi->fn;
                for (int k = 0; k < fi->nargs; ++k)
                {
                    if (k > 0)
                    {
                        if (peek() != ',') return fail (name + "() braucht " + juce::String (fi->nargs) + " Werte");
                        ++pos;
                    }
                    const int a = parseExpr();
                    if (a < 0) return -1;
                    n.arg[k] = a;
                }
                if (peek() != ')') return fail (name + "() braucht " + juce::String (fi->nargs) + " Werte");
                ++pos;
                n.nargs = fi->nargs;
                return add (n);
            }
            if (name == "pi") { Expr::Node n; n.value = 3.14159265f; return add (n); }
            const int vi = vars.indexOf (name);
            if (vi < 0) return fail ("unbekannter Name '" + name + "' (erlaubt: " + vars.joinIntoString (", ") + ")");
            Expr::Node n; n.op = Expr::Var; n.var = vi;
            e.constant = false;
            return add (n);
        }
        if (c == 0) return fail ("Formel endet zu frueh");
        return fail (juce::String ("unerwartetes Zeichen '") + juce::String::charToString (c) + "'");
    }
};

bool Expr::compile (const juce::String& text, const juce::StringArray& vars, juce::String& error)
{
    nodes.clear();
    constant = true;
    ExprParser p { *this, text, vars };
    root = p.parseExpr();
    if (root >= 0 && p.peek() != 0) { root = -1; p.fail ("unerwartetes Zeichen am Ende"); }
    if (root < 0)
    {
        error = "Formel \"" + text + "\": " + p.err;
        nodes.clear();
        return false;
    }
    if (constant) setConstant (evalNode (root, nullptr));
    return true;
}

float Expr::evalNode (int i, const float* v) const noexcept
{
    const auto& n = nodes[(size_t) i];
    auto A = [&] (int k) { return evalNode (n.arg[k], v); };
    switch (n.op)
    {
        case Num: return n.value;
        case Var: return v != nullptr ? v[n.var] : 0.0f;
        case Neg: return -A (0);
        case Add: return A (0) + A (1);
        case Sub: return A (0) - A (1);
        case Mul: return A (0) * A (1);
        case Div: { const float b = A (1); return std::abs (b) < 1.0e-12f ? 0.0f : A (0) / b; }
        case Pow: return std::pow (A (0), A (1));
        case Fn:
            switch (n.fn)
            {
                case FMin: return std::min (A (0), A (1));
                case FMax: return std::max (A (0), A (1));
                case FClamp: return std::clamp (A (0), A (1), std::max (A (1), A (2)));
                case FPow: return std::pow (A (0), A (1));
                case FExp: return std::exp (std::min (A (0), 80.0f));
                case FLog: return std::log (std::max (A (0), 1.0e-12f));
                case FLog10: return std::log10 (std::max (A (0), 1.0e-12f));
                case FSqrt: return std::sqrt (std::max (A (0), 0.0f));
                case FAbs: return std::abs (A (0));
                case FMap:
                case FLogMap:
                {
                    const float x = A (0), a = A (1), b = A (2), c = A (3), d = A (4);
                    float t = std::abs (b - a) < 1.0e-12f ? 0.0f : (x - a) / (b - a);
                    t = std::clamp (t, 0.0f, 1.0f);
                    if (n.fn == FMap || c <= 0.0f || d <= 0.0f) return c + (d - c) * t;
                    return c * std::pow (d / c, t);
                }
                case FDb: return std::pow (10.0f, A (0) * 0.05f);
                case FSin: return std::sin (A (0));
                case FCos: return std::cos (A (0));
                default: break;
            }
            break;
        default: break;
    }
    return 0.0f;
}

// ================================================================== Datei
namespace
{
struct NodeSpec { const char* type; const char* keys; const char* modes; const char* modeKey; };
const NodeSpec kNodeSpecs[] = {
    { "gain",       "db",                                           "",                                                   "" },
    { "filter",     "freq q db",                                     "lowpass highpass bandpass notch peak lowshelf highshelf", "mode" },
    { "shaper",     "drive bias output",                             "soft hard tube diode fuzz fold rectify",             "curve" },
    { "compressor", "threshold ratio attack release makeup",         "",                                                   "" },
    { "gate",       "threshold release",                             "",                                                   "" },
    { "delay",      "time feedback mix tone",                        "",                                                   "" },
    { "modulation", "rate depth mix feedback",                       "tremolo vibrato chorus flanger",                     "kind" },
    { "autowah",    "min max q sensitivity attack release",          "lowpass bandpass",                                   "mode" },
    { "pitch",      "semitones mix",                                 "",                                                   "" },
    { "crush",      "bits downsample",                               "",                                                   "" },
};

const NodeSpec* findSpec (const juce::String& t)
{
    for (auto& s : kNodeSpecs) if (t == s.type) return &s;
    return nullptr;
}

bool validId (const juce::String& id)
{
    if (id.isEmpty() || ! juce::CharacterFunctions::isLetter (id[0])) return false;
    for (auto c : id) if (! (juce::CharacterFunctions::isLetterOrDigit (c) || c == '_')) return false;
    static const juce::StringArray reserved { "exp1", "exp2", "bpm", "pi" };
    if (reserved.contains (id)) return false;
    for (auto& f : kFuncs) if (id == f.name) return false;
    return true;
}
}

const juce::StringArray& effectNodeTypes()
{
    static const juce::StringArray t = [] { juce::StringArray a; for (auto& s : kNodeSpecs) a.add (s.type); return a; }();
    return t;
}

bool parseEffect (const juce::String& text, EffectDef& out, juce::String& error)
{
    out = EffectDef();
    juce::var root;
    const auto res = juce::JSON::parse (text, root);
    if (res.failed() || ! root.isObject())
    {
        error = "Datei ist kein gueltiges JSON: " + res.getErrorMessage();
        return false;
    }
    if (! root.hasProperty ("dtmeff")) { error = "Kein DTM-Effekt (Eintrag \"dtmeff\": 1 fehlt)"; return false; }
    out.version = (int) root["dtmeff"];
    if (out.version > 1) { error = "Effekt braucht eine neuere Titan-Version (Format " + juce::String (out.version) + ")"; return false; }
    out.name = root["name"].toString().trim();
    if (out.name.isEmpty()) { error = "\"name\" fehlt"; return false; }
    out.author = root["author"].toString();
    out.description = root["description"].toString();
    out.category = root["category"].toString();

    // ---------------------------------------------------------- Regler
    if (auto* ps = root["params"].getArray())
    {
        if (ps->size() > EffectDef::maxParams) { error = "Hoechstens 8 Regler erlaubt"; return false; }
        for (int i = 0; i < ps->size(); ++i)
        {
            const auto& p = ps->getReference (i);
            const juce::String where = "Regler " + juce::String (i + 1);
            EffectParamDef d;
            d.id = p["id"].toString();
            if (! validId (d.id)) { error = where + ": ungueltige \"id\" '" + d.id + "' (Buchstaben, Ziffern, _; nicht exp1/exp2/bpm)"; return false; }
            for (auto& o : out.params) if (o.id == d.id) { error = where + ": \"id\" '" + d.id + "' doppelt"; return false; }
            auto& sp = d.spec;
            sp.key = "p" + juce::String (i + 1);
            sp.name = p.hasProperty ("name") ? p["name"].toString() : d.id;
            sp.unit = p["unit"].toString();
            if (auto* ch = p["choices"].getArray())
            {
                sp.type = PType::Choice;
                for (auto& c : *ch) sp.choices.add (c.toString());
                if (sp.choices.size() < 2) { error = where + ": \"choices\" braucht mindestens 2 Eintraege"; return false; }
                sp.min = 0; sp.max = (float) (sp.choices.size() - 1);
                sp.def = std::clamp ((float) (double) p.getProperty ("default", 0), sp.min, sp.max);
                sp.decimals = 0;
            }
            else if (p["type"].toString() == "switch")
            {
                sp.type = PType::Bool;
                sp.min = 0; sp.max = 1;
                sp.def = (bool) p.getProperty ("default", false) ? 1.0f : 0.0f;
                sp.decimals = 0;
            }
            else
            {
                sp.type = PType::Float;
                sp.min = (float) (double) p.getProperty ("min", 0.0);
                sp.max = (float) (double) p.getProperty ("max", 10.0);
                if (! (sp.max > sp.min)) { error = where + ": \"max\" muss groesser als \"min\" sein"; return false; }
                sp.def = std::clamp ((float) (double) p.getProperty ("default", sp.min), sp.min, sp.max);
                sp.decimals = (int) p.getProperty ("decimals", (sp.max - sp.min) > 50 ? 0 : 1);
                if ((bool) p.getProperty ("log", false))
                {
                    if (sp.min <= 0) { error = where + ": \"log\" braucht \"min\" > 0"; return false; }
                    sp.centre = std::sqrt (sp.min * sp.max);
                }
            }
            out.params.push_back (d);
        }
    }
    for (auto& p : out.params) out.variables.add (p.id);
    out.variables.addArray (juce::StringArray { "exp1", "exp2", "bpm" });

    // ---------------------------------------------------------- Kette
    auto* ch = root["chain"].getArray();
    if (ch == nullptr || ch->isEmpty()) { error = "\"chain\" fehlt oder ist leer"; return false; }
    if (ch->size() > EffectDef::maxNodes) { error = "Hoechstens 24 Bausteine erlaubt"; return false; }
    for (int i = 0; i < ch->size(); ++i)
    {
        const auto& n = ch->getReference (i);
        const juce::String where = "Baustein " + juce::String (i + 1);
        EffectNodeDef d;
        d.type = n["type"].toString();
        const auto* spec = findSpec (d.type);
        if (spec == nullptr)
        {
            error = where + ": unbekannter \"type\" '" + d.type + "' (moeglich: " + effectNodeTypes().joinIntoString (", ") + ")";
            return false;
        }
        const auto keys = juce::StringArray::fromTokens (spec->keys, " ", "");
        const auto modes = juce::StringArray::fromTokens (spec->modes, " ", "");
        const juce::String modeKey (spec->modeKey);
        if (modeKey.isNotEmpty())
        {
            d.mode = n.getProperty (modeKey, modes[0]).toString();
            if (! modes.contains (d.mode)) { error = where + " (" + d.type + "): \"" + modeKey + "\" '" + d.mode + "' unbekannt (moeglich: " + modes.joinIntoString (", ") + ")"; return false; }
        }
        if (d.type == "modulation")
        {
            d.wave = n.getProperty ("wave", "sine").toString();
            if (! juce::StringArray { "sine", "triangle", "square" }.contains (d.wave)) { error = where + ": \"wave\" muss sine, triangle oder square sein"; return false; }
        }
        if (auto* obj = n.getDynamicObject())
            for (auto& prop : obj->getProperties())
            {
                const auto k = prop.name.toString();
                if (k == "type" || k == modeKey || k == "wave" || k == "comment" || k == "name") continue;
                if (! keys.contains (k)) { error = where + " (" + d.type + "): unbekannter Wert \"" + k + "\" (moeglich: " + keys.joinIntoString (", ") + ")"; return false; }
                Expr e;
                const auto& v = prop.value;
                if (v.isString())
                {
                    juce::String perr;
                    if (! e.compile (v.toString(), out.variables, perr)) { error = where + " (" + d.type + "), \"" + k + "\": " + perr; return false; }
                }
                else if (v.isDouble() || v.isInt() || v.isInt64() || v.isBool()) e.setConstant ((float) (double) v);
                else { error = where + ", \"" + k + "\": Zahl oder Formel erwartet"; return false; }
                d.args[k] = e;
            }
        out.chain.push_back (std::move (d));
    }
    return true;
}

bool loadEffectFile (const juce::File& f, EffectDef& out, juce::String& error)
{
    if (! f.existsAsFile()) { error = "Datei fehlt: " + f.getFileName(); return false; }
    if (f.getSize() > 256 * 1024) { error = "Datei zu gross"; return false; }
    return parseEffect (f.loadFileAsString(), out, error);
}
} // namespace dtm
