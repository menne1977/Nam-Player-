#include "UiSettings.h"
#include "LookAndFeel.h"

namespace dtm::UiSettings
{
juce::PropertiesFile& props()
{
    static juce::PropertiesFile pf (juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                        .getChildFile ("NAM Player").getChildFile ("oberflaeche.xml"),
                                    []
                                    {
                                        juce::PropertiesFile::Options o;
                                        o.storageFormat = juce::PropertiesFile::storeAsXML;
                                        o.millisecondsBeforeSaving = 300;
                                        return o;
                                    }());
    return pf;
}

const std::vector<ColourSlot>& colourSlots()
{
    static const std::vector<ColourSlot> s = {
        { "c_accent", "Akzent (Knöpfe, Regler)", juce::Colour (0xffff8a3d) },
        { "c_bg",     "Hintergrund",             juce::Colour (0xff0f1114) },
        { "c_text",   "Schrift",                 juce::Colour (0xffe8ebef) },
        { "c_laneA",  "NAM 1 (Spur A)",          juce::Colour (0xffff8a3d) },
        { "c_laneB",  "NAM 2 (Spur B)",          juce::Colour (0xff4c9bef) },
        { "c_laneC",  "NAM 3 (Spur C)",          juce::Colour (0xff5ccf72) },
    };
    return s;
}

juce::Colour getColour (const juce::String& key)
{
    for (const auto& c : colourSlots())
        if (key == c.key)
        {
            const auto v = props().getValue (key);
            return v.isEmpty() ? c.def : juce::Colour::fromString (v);
        }
    return juce::Colours::grey;
}

void setColour (const juce::String& key, juce::Colour c)
{
    props().setValue (key, c.withAlpha (1.0f).toString());
    applyTheme();
}

void resetColours()
{
    for (const auto& c : colourSlots()) props().removeValue (c.key);
    applyTheme();
}

const std::vector<Skin>& builtinSkins()
{
    static const std::vector<Skin> s = {
        { "Titan Orange (Standard)", "ff8a3d", "0f1114", "e8ebef", "ff8a3d", "4c9bef", "5ccf72" },
        { "Studio Blau",             "3b9cff", "0b1220", "e6eefc", "3b9cff", "ff8a3d", "5ccf72" },
        { "Matrix Gruen",            "39e07a", "08110c", "dcf5e6", "39e07a", "4c9bef", "ffcf3d" },
        { "Rot Metal",               "ff3b3b", "120a0b", "f2e6e6", "ff3b3b", "ff9a3d", "4c9bef" },
        { "Violett Nacht",           "b678ff", "100c18", "ece6f7", "b678ff", "4cc9ef", "ff7ab8" },
    };
    return s;
}

void applySkin (const Skin& s)
{
    clearSkinImages();
    const char* keys[] = { "c_accent", "c_bg", "c_text", "c_laneA", "c_laneB", "c_laneC" };
    const char* vals[] = { s.accent, s.bg, s.text, s.laneA, s.laneB, s.laneC };
    for (int i = 0; i < 6; ++i) props().setValue (keys[i], juce::Colour::fromString ("ff" + juce::String (vals[i])).toString());
    applyTheme();
}

namespace
{
bool parseColour (const juce::var& v, juce::Colour& out)
{
    auto t = v.toString().trim().trimCharactersAtStart ("#");
    if (t.length() == 6 && t.containsOnly ("0123456789abcdefABCDEF")) { out = juce::Colour::fromString ("ff" + t); return true; }
    if (t.length() == 8 && t.containsOnly ("0123456789abcdefABCDEF")) { out = juce::Colour::fromString (t).withAlpha (1.0f); return true; }
    return false;
}
}

// ------------------------------------------------------------ Design-Grafiken
namespace
{
struct ImgKey { const char* key; std::vector<const char*> names; juce::Image* target; };   // vector: initializer_list wuerde hier ins Leere zeigen
std::vector<ImgKey> imageKeys()
{
    return {
        { "hintergrund", { "hintergrund", "background", "bg_image" }, &SkinImages::background },
        { "kopfleiste",  { "kopfleiste", "header" },                  &SkinImages::header },
        { "kette",       { "kette", "chain" },                        &SkinImages::chain },
        { "bedienfeld",  { "bedienfeld", "panel" },                   &SkinImages::panel },
        { "regler",      { "regler", "knob" },                        &SkinImages::knob },
        { "logo",        { "logo" },                                  &SkinImages::logo },
    };
}

juce::File designsFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player").getChildFile ("Designs");
}

// Liest die Bild-Angaben aus dem JSON (Objekt "bilder" oder direkt) -> Dateien relativ zur Design-Datei
std::vector<std::pair<juce::Image*, juce::File>> imageFilesOf (const juce::var& j, const juce::File& skinFile)
{
    std::vector<std::pair<juce::Image*, juce::File>> out;
    const auto obj = j.hasProperty ("bilder") ? j["bilder"] : j.hasProperty ("images") ? j["images"] : j;
    for (auto& k : imageKeys())
        for (auto n : k.names)
            if (obj.hasProperty (n) && obj[n].isString() && obj[n].toString().trim().isNotEmpty())
            {
                const auto rel = obj[n].toString().trim();
                const auto f = juce::File::isAbsolutePath (rel) ? juce::File (rel) : skinFile.getParentDirectory().getChildFile (rel);
                out.emplace_back (k.target, f);
                break;
            }
    return out;
}

float opacityOf (const juce::var& j)
{
    for (auto n : { "deckkraft", "abdunkeln", "panelOpacity" })
        if (j.hasProperty (n)) return juce::jlimit (0.0f, 1.0f, (float) (double) j[n]);
    return 0.8f;
}
} // namespace

void clearSkinImages()
{
    for (auto& k : imageKeys()) *k.target = {};
    SkinImages::panelOpacity = 0.8f;
    props().removeValue ("skinFile");
}

bool loadSkinImages (juce::String* report)
{
    for (auto& k : imageKeys()) *k.target = {};
    const auto path = props().getValue ("skinFile");
    if (path.isEmpty()) return false;
    const juce::File f (path);
    const auto j = juce::JSON::parse (f);
    if (! j.isObject()) return false;
    SkinImages::panelOpacity = opacityOf (j);
    int ok = 0, bad = 0;
    for (auto& [img, file] : imageFilesOf (j, f))
    {
        if (! file.existsAsFile()) continue;   // jedes Bild ist freiwillig
        *img = juce::ImageFileFormat::loadFrom (file);
        if (img->isValid()) ++ok;
        else { ++bad; if (report != nullptr) *report << juce::String::fromUTF8 ("Bild nicht lesbar (PNG/JPG nehmen): ") << file.getFileName() << "\n"; }
    }
    return ok > 0;
}

juce::File activeSkinFile() { const auto p = props().getValue ("skinFile"); return p.isEmpty() ? juce::File() : juce::File (p); }

bool loadSkinFile (const juce::File& f, juce::String& error)
{
    const auto j = juce::JSON::parse (f);
    if (! j.isObject()) { error = juce::String::fromUTF8 ("Keine gültige Design-Datei (JSON)"); return false; }
    // Namen wie in der Datei: accent, background, text, laneA, laneB, laneC (auch "bg", "nam1" usw.)
    struct Map { const char* key; std::initializer_list<const char*> names; };
    const Map maps[] = {
        { "c_accent", { "accent", "akzent" } }, { "c_bg", { "background", "bg", "hintergrund" } }, { "c_text", { "text", "schrift" } },
        { "c_laneA", { "laneA", "nam1" } }, { "c_laneB", { "laneB", "nam2" } }, { "c_laneC", { "laneC", "nam3" } },
    };
    int found = 0;
    std::vector<std::pair<const char*, juce::Colour>> vals;
    for (auto& m : maps)
        for (auto n : m.names)
            if (j.hasProperty (n)) { juce::Colour c; if (parseColour (j[n], c)) { vals.emplace_back (m.key, c); ++found; } break; }
    const auto imgs = imageFilesOf (j, f);
    if (found == 0 && imgs.empty()) { error = "Keine Farben oder Bilder gefunden (erwartet: accent, background, text … als #RRGGBB und/oder \"bilder\")"; return false; }
    for (auto& v : vals) props().setValue (v.first, v.second.withAlpha (1.0f).toString());

    // Grafiken: Design samt Bildern nach Dokumente/NAM Player/Designs/<Name>/ kopieren, damit es auch
    // nach dem Verschieben der Originaldateien bleibt. (Liegt es schon dort, wird es direkt benutzt.)
    clearSkinImages();
    if (! imgs.empty())
    {
        juce::File use = f;
        if (! f.isAChildOf (designsFolder()))
        {
            const auto name = juce::File::createLegalFileName (j.hasProperty ("name") ? j["name"].toString() : f.getFileNameWithoutExtension());
            const auto dir = designsFolder().getChildFile (name.isEmpty() ? "Design" : name);
            dir.createDirectory();
            use = dir.getChildFile (f.getFileName());
            f.copyFileTo (use);
            for (auto& [img, file] : imgs)
            {
                juce::ignoreUnused (img);
                const auto rel = file.getRelativePathFrom (f.getParentDirectory());
                const auto dest = rel.startsWith ("..") || juce::File::isAbsolutePath (rel) ? dir.getChildFile (file.getFileName()) : dir.getChildFile (rel);
                dest.getParentDirectory().createDirectory();
                file.copyFileTo (dest);
            }
            // absolute/fremde Pfade auf die Kopien umschreiben
            if (auto* o = j.getDynamicObject())
            {
                auto target = j.hasProperty ("bilder") ? j["bilder"] : j.hasProperty ("images") ? j["images"] : j;
                if (auto* t = target.getDynamicObject())
                    for (auto& [img, file] : imgs)
                        for (auto& prop : t->getProperties())
                            if (prop.value.isString() && (prop.value.toString().contains ("/") || prop.value.toString().contains ("\\")) && prop.value.toString().endsWith (file.getFileName())
                                && (prop.value.toString().startsWith ("..") || juce::File::isAbsolutePath (prop.value.toString())))
                                t->setProperty (prop.name, file.getFileName());
                juce::ignoreUnused (o);
                use.replaceWithText (juce::JSON::toString (j));
            }
        }
        props().setValue ("skinFile", use.getFullPathName());
        juce::String rep;
        if (! loadSkinImages (&rep) && found == 0) { error = "Keine Bilder lesbar.\n" + rep; return false; }
        if (rep.isNotEmpty()) error = rep;   // Hinweis, kein Abbruch
    }
    applyTheme();
    return true;
}

// Vorlage fuer andere KIs / Grafikprogramme: Ordner mit Design-Datei, Platzhalter-Bildern in den richtigen
// Groessen, Bildschirmfoto der aktuellen Oberflaeche und einer Anleitung.
juce::File writeSkinTemplate (const juce::Image& screenshot)
{
    const auto dir = designsFolder().getChildFile ("Vorlage fuer KI");
    dir.createDirectory();
    auto makeImg = [] (int w, int h, juce::Colour c, const juce::String& label)
    {
        juce::Image im (juce::Image::ARGB, w, h, true);
        juce::Graphics g (im);
        g.setGradientFill (juce::ColourGradient (c.brighter (0.2f), 0, 0, c.darker (0.6f), 0, (float) h, false));
        g.fillAll();
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawRect (0, 0, w, h, 2);
        g.setFont (juce::FontOptions (juce::jmin (40.0f, h * 0.3f)));
        g.drawText (label + "  " + juce::String (w) + " x " + juce::String (h), 0, 0, w, h, juce::Justification::centred);
        return im;
    };
    auto save = [&dir] (const juce::Image& im, const char* name)
    {
        juce::PNGImageFormat png;
        auto f = dir.getChildFile (name);
        f.deleteFile();
        juce::FileOutputStream os (f);
        if (os.openedOk()) png.writeImageToStream (im, os);
    };
    const auto bg = getColour ("c_bg"), ac = getColour ("c_accent");
    save (makeImg (1280, 920, bg.brighter (0.15f), "hintergrund.png"), "hintergrund.png");
    save (makeImg (1280, 64, bg.brighter (0.3f), "kopfleiste.png"), "kopfleiste.png");
    save (makeImg (1280, 230, bg.brighter (0.2f), "kette.png"), "kette.png");
    save (makeImg (1280, 596, bg.brighter (0.25f), "bedienfeld.png"), "bedienfeld.png");
    {
        juce::Image knob (juce::Image::ARGB, 256, 256, true);
        juce::Graphics g (knob);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a626c), 40, 40, juce::Colour (0xff15181c), 216, 216, false));
        g.fillEllipse (16, 16, 224, 224);
        g.setColour (ac);
        g.fillRoundedRectangle (122, 26, 12, 90, 6);   // Zeiger nach oben
        save (knob, "regler.png");
    }
    {
        juce::Image logo (juce::Image::ARGB, 380, 110, true);
        juce::Graphics g (logo);
        g.setColour (ac);
        g.setFont (juce::FontOptions (64.0f, juce::Font::bold));
        g.drawText ("NAM PLAYER", 0, 0, 380, 110, juce::Justification::centredLeft);
        save (logo, "logo.png");
    }
    if (screenshot.isValid()) save (screenshot, "aktuelle-oberflaeche.png");

    auto* o = new juce::DynamicObject();
    o->setProperty ("name", "Mein Design");
    auto hex = [] (const char* key) { return "#" + getColour (key).toDisplayString (false).toLowerCase(); };
    o->setProperty ("accent", hex ("c_accent"));
    o->setProperty ("background", hex ("c_bg"));
    o->setProperty ("text", hex ("c_text"));
    o->setProperty ("laneA", hex ("c_laneA"));
    o->setProperty ("laneB", hex ("c_laneB"));
    o->setProperty ("laneC", hex ("c_laneC"));
    o->setProperty ("deckkraft", 0.8);
    auto* b = new juce::DynamicObject();
    for (auto n : { "hintergrund", "kopfleiste", "kette", "bedienfeld", "regler", "logo" }) b->setProperty (n, juce::String (n) + ".png");
    o->setProperty ("bilder", juce::var (b));
    dir.getChildFile ("design.dtmskin").replaceWithText (juce::JSON::toString (juce::var (o)));

    dir.getChildFile ("ANLEITUNG-FUER-KI.txt").replaceWithText (juce::String::fromUTF8 (
        "NAM Player – Design-Vorlage\n"
        "===========================\n\n"
        "Diese Anleitung kannst du einer anderen KI (oder einem Grafikprogramm) zusammen mit\n"
        "'aktuelle-oberflaeche.png' geben. Sie soll neue Bilder mit GENAU diesen Namen und Größen liefern:\n\n"
        "  hintergrund.png   1280 x 920   ganzes Fenster (wird überall durchscheinend gezeigt)\n"
        "  kopfleiste.png    1280 x 64    oberste Leiste (Logo, IN/OUT, Preset)\n"
        "  kette.png         1280 x 230   Bereich der Signalkette (Effekt-Kacheln liegen darüber)\n"
        "  bedienfeld.png    1280 x 596   unterer Bereich mit den Drehreglern\n"
        "  regler.png        256 x 256    Drehregler-Kappe von oben, durchsichtiger Hintergrund (PNG),\n"
        "                                 Zeiger/Markierung zeigt GERADE NACH OBEN – das Programm dreht das Bild\n"
        "  logo.png          ca. 380 x 110  Logo, durchsichtiger Hintergrund\n\n"
        "Regeln:\n"
        "- Jedes Bild ist freiwillig. Fehlt eines, zeichnet der NAM Player diese Stelle wie gewohnt.\n"
        "- Gibt es nur hintergrund.png, wird es für alle Flächen benutzt.\n"
        "- Bilder eher ruhig und dunkel halten: Schrift und Regler liegen darüber.\n"
        "- 'deckkraft' in design.dtmskin (0 bis 1) legt fest, wie stark die Flächen über den Bildern\n"
        "  abgedunkelt werden (0 = Bild voll sichtbar, 1 = Bild unsichtbar). Gut: 0.6 bis 0.85.\n"
        "- Farben in design.dtmskin als #RRGGBB: accent (Knöpfe/Regler), background, text,\n"
        "  laneA/laneB/laneC (Farben der drei NAM-Spuren).\n\n"
        "Laden: im NAM Player 'Ansicht' -> 'Design' -> 'Design aus Datei laden …' -> design.dtmskin wählen.\n"
        "Ändern: Bilder in diesem Ordner ersetzen und 'Design neu laden' wählen.\n"));
    return dir;
}

bool saveSkinFile (const juce::File& f)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("name", f.getFileNameWithoutExtension());
    auto hex = [] (const char* key) { return "#" + getColour (key).toDisplayString (false).toLowerCase(); };
    o->setProperty ("accent", hex ("c_accent"));
    o->setProperty ("background", hex ("c_bg"));
    o->setProperty ("text", hex ("c_text"));
    o->setProperty ("laneA", hex ("c_laneA"));
    o->setProperty ("laneB", hex ("c_laneB"));
    o->setProperty ("laneC", hex ("c_laneC"));
    // aktive Grafiken mitnehmen (als volle Pfade)
    const auto act = activeSkinFile();
    if (act.existsAsFile() && SkinImages::any())
    {
        const auto j = juce::JSON::parse (act);
        auto* b = new juce::DynamicObject();
        for (auto& [img, file] : imageFilesOf (j, act))
            for (auto& k : imageKeys())
                if (k.target == img) b->setProperty (k.key, file.getFullPathName());
        o->setProperty ("bilder", juce::var (b));
        o->setProperty ("deckkraft", SkinImages::panelOpacity);
    }
    return f.replaceWithText (juce::JSON::toString (juce::var (o)));
}

namespace
{
juce::Colour offset (juce::Colour base, int d)
{
    auto ch = [d] (juce::uint8 v) { return (juce::uint8) juce::jlimit (0, 255, (int) v + d); };
    return juce::Colour (ch (base.getRed()), ch (base.getGreen()), ch (base.getBlue()));
}
}

void applyTheme()
{
    const auto bg = getColour ("c_bg");
    // Abstufungen wie beim Original (0f1114 -> 171a1f usw.)
    Theme::bg = bg;
    Theme::bgDeep = offset (bg, -5);
    Theme::panel = offset (bg, 8);
    Theme::panelHi = offset (bg, 16);
    Theme::panelLo = offset (bg, 4);
    Theme::line = offset (bg, 28);
    Theme::lineHi = offset (bg, 43);
    const auto tx = getColour ("c_text");
    Theme::text = tx;
    Theme::textDim = tx.interpolatedWith (bg, 0.38f);
    Theme::textFaint = tx.interpolatedWith (bg, 0.58f);
    Theme::accent = getColour ("c_accent");
    Theme::laneA = getColour ("c_laneA");
    Theme::laneB = getColour ("c_laneB");
    Theme::laneC = getColour ("c_laneC");
}

double getScale() { return juce::jlimit (0.4, 2.5, props().getDoubleValue ("viewScale", 1.0)); }
void setScale (double s) { props().setValue ("viewScale", s); }
int getStartMode() { return juce::jlimit (0, 2, props().getIntValue ("startMode", 0)); }
void setStartMode (int m) { props().setValue ("startMode", m); }

bool getIrVorlauf() { return props().getBoolValue ("irVorlauf", true); }
void setIrVorlauf (bool on) { props().setValue ("irVorlauf", on); }
bool helpEnabled() { return props().getBoolValue ("help", true); }
void setHelpEnabled (bool on) { props().setValue ("help", on); }
bool splashEnabled() { return props().getBoolValue ("splash", true); }
void setSplashEnabled (bool on) { props().setValue ("splash", on); }
juce::File splashImageFile()
{
    const auto p = props().getValue ("splashImage");
    return p.isEmpty() ? juce::File() : juce::File (p);
}
void setSplashImageFile (const juce::File& f) { props().setValue ("splashImage", f == juce::File() ? juce::String() : f.getFullPathName()); }
}
