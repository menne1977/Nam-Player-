#include "Tone3000Window.h"
#include "Tips.h"
#include "LookAndFeel.h"
#include "UiSettings.h"
#include "../PluginProcessor.h"
#include <atomic>
#include <cstring>
#include <map>
#include <set>

namespace dtm::Tone3000
{
namespace
{
const juce::String kApi = "https://www.tone3000.com/api/v1";

// ---------------------------------------------------------------- Anmeldung / Netz
juce::CriticalSection authLock;

juce::String getP (const char* k) { return UiSettings::props().getValue (k, {}); }
void setP (const char* k, const juce::String& v) { UiSettings::props().setValue (k, v); UiSettings::props().saveIfNeeded(); }

struct Reply { int status = 0; juce::String body; juce::var json; };

Reply httpCall (const juce::String& url, const juce::String& token, const juce::String& formBody = {}, bool post = false)
{
    Reply r;
    juce::URL u (url);
    juce::String headers;
    if (token.isNotEmpty()) headers << "Authorization: Bearer " << token << "\r\n";
    if (post) { headers << "Content-Type: application/x-www-form-urlencoded\r\n"; u = u.withPOSTData (formBody); }
    int status = 0;
    auto opt = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                   .withConnectionTimeoutMs (15000).withExtraHeaders (headers).withStatusCode (&status).withNumRedirectsToFollow (5)
                   .withHttpRequestCmd (post ? "POST" : "GET");
    if (auto in = u.createInputStream (opt))
    {
        r.body = in->readEntireStreamAsString();
        r.status = status;
        r.json = juce::JSON::parse (r.body);
    }
    return r;
}

juce::int64 expiryFrom (const juce::var& j)
{
    const double secs = j.hasProperty ("expires_in") ? (double) j["expires_in"] : 3600.0;
    return juce::Time::currentTimeMillis() + (juce::int64) (juce::jmax (60.0, secs) * 1000.0) - 30000;
}

// staleAccess: der Zugang, der abgelaufen/abgelehnt war. Hat ein anderer Thread inzwischen erneuert, nichts tun.
bool refreshTokens (const juce::String& staleAccess)
{
    const juce::ScopedLock sl (authLock);
    const auto now = getP ("t3k_access");
    if (now.isNotEmpty() && now != staleAccess && juce::Time::currentTimeMillis() < getP ("t3k_expires").getLargeIntValue())
        return true;
    const auto rt = getP ("t3k_refresh");
    if (rt.isEmpty()) return false;
    const auto r = httpCall (kApi + "/oauth/token", {}, "grant_type=refresh_token&refresh_token=" + juce::URL::addEscapeChars (rt, true)
                                                          + "&client_id=" + juce::URL::addEscapeChars (getP ("t3k_client"), true), true);
    if (r.status != 200 || ! r.json.hasProperty ("access_token"))
    {
        // nur bei echter Ablehnung abmelden, nicht bei kurzem Netzausfall
        if (r.status == 400 || r.status == 401) { setP ("t3k_access", {}); setP ("t3k_refresh", {}); }
        return false;
    }
    setP ("t3k_access", r.json["access_token"].toString());
    if (r.json.hasProperty ("refresh_token")) setP ("t3k_refresh", r.json["refresh_token"].toString());
    setP ("t3k_expires", juce::String (expiryFrom (r.json)));
    return true;
}

bool loggedIn() { return getP ("t3k_access").isNotEmpty() || getP ("t3k_refresh").isNotEmpty(); }

void ensureFresh()
{
    const auto tok = getP ("t3k_access");
    if (tok.isEmpty() || juce::Time::currentTimeMillis() > getP ("t3k_expires").getLargeIntValue())
        refreshTokens (tok);
}

Reply apiGet (const juce::String& urlOrPath)
{
    ensureFresh();
    const auto url = urlOrPath.startsWith ("http") ? urlOrPath : kApi + urlOrPath;
    const auto tok = getP ("t3k_access");
    auto r = httpCall (url, tok);
    if (r.status == 401 && refreshTokens (tok)) r = httpCall (url, getP ("t3k_access"));
    return r;
}

juce::String esc (const juce::String& s) { return juce::URL::addEscapeChars (s, true); }

// ---------------------------------------------------------------- Datensaetze
struct ToneRow
{
    juce::String id, title, gear, creator, format, imageUrl;
    int downloads = 0;
    juce::File localDir;   // nur fuer "Gespeichert"
};

struct ModelRow
{
    juce::String id, name, url;
    juce::File file;       // Zieldatei auf der Platte
    bool saved = false;
};

juce::String cleanName (const juce::String& s)
{
    auto t = s.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ._-+()");
    t = t.trim();
    while (t.startsWithChar ('.')) t = t.substring (1);
    return t.isEmpty() ? juce::String ("ohne Name") : t.substring (0, 80);
}

juce::File baseFolder (TitanProcessor& p, bool ir)
{
    auto f = (ir ? p.getPresets().getUserIRFolder() : p.getPresets().getUserNamFolder()).getChildFile ("TONE3000");
    f.createDirectory();
    return f;
}

// Ordnung auf der Platte: TONE3000 / Gitarre|Bass / Art (Amp, Pedal, ...) / Titel / Modelle
bool looksBass (const juce::String& title, const juce::String& gear)
{
    const auto t = (title + " " + gear).toLowerCase();
    return t.contains ("bass") || t.contains ("ampeg") || t.contains ("svt") || t.contains (" 8x10") || t.contains ("darkglass") || t.contains ("sansamp") || t.contains ("bassman bass");
}

juce::String kindFolderName (const juce::String& gearRaw, bool ir)
{
    const auto g = gearRaw.toLowerCase().replaceCharacter ('_', ' ').replaceCharacter ('-', ' ');
    if (ir || g == "ir" || g == "cab" || g.contains ("impulse")) return juce::String::fromUTF8 ("Boxen (IR)");
    if (g.contains ("full") || g.contains ("rig") || g.contains ("amp cab")) return "Full Rig (Amp + Box)";
    if (g.contains ("pedal") || g.contains ("stomp")) return "Pedale";
    if (g.contains ("outboard") || g.contains ("studio")) return "Outboard und Studio";
    if (g.contains ("space") || g.contains ("raum")) return "Raum";
    if (g.contains ("experimental")) return "Experimentell";
    if (g.contains ("amp")) return juce::String::fromUTF8 ("Verstärker (Amp)");
    return "Sonstiges";
}

// instr: 0 = automatisch erkennen, 1 = Gitarre, 2 = Bass
juce::File toneFolder (TitanProcessor& p, bool ir, const juce::String& title, const juce::String& gear, int instr)
{
    const bool bass = instr == 2 || (instr == 0 && looksBass (title, gear));
    auto d = baseFolder (p, ir).getChildFile (bass ? "Bass" : "Gitarre").getChildFile (kindFolderName (gear, ir)).getChildFile (cleanName (title));
    return d;
}

juce::String extOfUrl (const juce::String& url)
{
    auto path = url.upToFirstOccurrenceOf ("?", false, false);
    auto e = path.fromLastOccurrenceOf (".", false, false).toLowerCase();
    if (e == "nam" || e == "wav" || e == "aif" || e == "aiff") return "." + e;
    return ".nam";
}

bool isIrFile (const juce::File& f) { return f.hasFileExtension ("wav;aif;aiff"); }

juce::String userName (const juce::var& u)
{
    if (auto* o = u.getDynamicObject())
    {
        for (auto* k : { "username", "name", "display_name" })
            if (o->hasProperty (k)) return o->getProperty (k).toString();
        return {};
    }
    return u.toString();
}

class Panel;

// ---------------------------------------------------------------- Oberflaeche
class Panel : public juce::Component, private juce::ListBoxModel, private juce::Timer
{
public:
    Panel (TitanProcessor& p, std::function<int()> slotFn, std::function<void()> loadedFn)
        : proc (p), currentSlot (std::move (slotFn)), onLoaded (std::move (loadedFn))
    {
        alive = std::make_shared<std::atomic<bool>> (true);
        setSize (1060, 660);

        title.setText ("TONE3000", juce::dontSendNotification);
        title.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        title.setColour (juce::Label::textColourId, Theme::accent);
        addAndMakeVisible (title);
        addAndMakeVisible (link);
        link.setButtonText ("tone3000.com");
        link.setFont (juce::FontOptions (14.0f), false, juce::Justification::centredRight);
        link.setURL (juce::URL ("https://www.tone3000.com"));

        clientEd.setTextToShowWhenEmpty (juce::String::fromUTF8 ("Schlüssel (Client-ID) von tone3000.com/api"), Theme::textFaint);
        clientEd.setText (getP ("t3k_client"), false);
        clientEd.onTextChange = [this] { setP ("t3k_client", clientEd.getText().trim()); };
        addAndMakeVisible (clientEd);

        addAndMakeVisible (loginBtn);
        loginBtn.onClick = [this] { loggedIn() ? logout() : startLogin(); };

        for (auto n : { "TONE3000 durchsuchen", "Meine Favoriten", "Meine eigenen", "Schon geladen", "Gespeichert (offline)" })
            mode.addItem (juce::String::fromUTF8 (n), mode.getNumItems() + 1);
        mode.setSelectedId (1, juce::dontSendNotification);
        mode.onChange = [this] { updateFilterUi(); reloadTones(); };
        addAndMakeVisible (mode);

        for (auto n : { "Alle Arten", "Full Rig (Amp + Box)", "Amp", "Pedal", "Outboard / Studio", "Box / IR", "Raum", "Experimentell" })
            kind.addItem (juce::String::fromUTF8 (n), kind.getNumItems() + 1);
        kind.setSelectedId (1, juce::dontSendNotification);
        kind.onChange = [this] { if (mode.getSelectedId() == 1) reloadTones(); else applyFilter(); };
        addAndMakeVisible (kind);

        // weitere Filter wie auf der Webseite
        for (auto n : { "Sortierung: passend", "Gerade beliebt", "Neueste zuerst", "Älteste zuerst", "Meiste Downloads" })
            sortBox.addItem (juce::String::fromUTF8 (n), sortBox.getNumItems() + 1);
        sortBox.setSelectedId (2, juce::dontSendNotification);
        for (auto n : { "Alle Größen", "Standard", "Lite", "Feather", "Nano", "Eigene Größe" })
            sizeBox.addItem (juce::String::fromUTF8 (n), sizeBox.getNumItems() + 1);
        sizeBox.setSelectedId (1, juce::dontSendNotification);
        for (auto n : { "NAM und IR", "Nur NAM", "Nur IR" })
            formatBox.addItem (juce::String::fromUTF8 (n), formatBox.getNumItems() + 1);
        formatBox.setSelectedId (1, juce::dontSendNotification);
        sortBox.setTooltip (juce::String::fromUTF8 ("Reihenfolge der Ergebnisse"));
        sizeBox.setTooltip (juce::String::fromUTF8 ("Modellgröße: Standard = beste Qualität, Nano = wenig Rechenleistung"));
        formatBox.setTooltip (juce::String::fromUTF8 ("NAM = Amp/Pedal-Modelle, IR = Boxen"));
        verifiedBtn.setTooltip (juce::String::fromUTF8 ("Nur Töne von geprüften Erstellern"));
        calibratedBtn.setTooltip (juce::String::fromUTF8 ("Nur kalibrierte Modelle (Eingangspegel bekannt)"));
        creatorEd.setTextToShowWhenEmpty (juce::String::fromUTF8 ("Ersteller (Benutzername)"), Theme::textFaint);
        creatorEd.onReturnKey = [this] { reloadTones(); };
        for (auto* c : { &sortBox, &sizeBox, &formatBox })
        {
            c->onChange = [this] { reloadTones(); };
            addAndMakeVisible (c);
        }
        for (auto* b : { &verifiedBtn, &calibratedBtn })
        {
            b->onClick = [this] { reloadTones(); };
            addAndMakeVisible (b);
        }
        addAndMakeVisible (creatorEd);

        searchEd.setTextToShowWhenEmpty (juce::String::fromUTF8 ("Suchbegriff (leer lassen = alles zeigen), z. B. Marshall, Fender, Boost …"), Theme::textFaint);
        searchEd.onReturnKey = [this] { searchNow(); };
        addAndMakeVisible (searchEd);
        addAndMakeVisible (searchBtn);
        searchBtn.onClick = [this] { searchNow(); };

        toneList.setModel (this);
        modelList.setModel (&modelModel);
        toneList.setRowHeight (54);
        modelList.setRowHeight (34);
        addAndMakeVisible (toneList);
        addAndMakeVisible (modelList);
        modelModel.owner = this;

        for (auto* b : { &saveBtn, &loadBtn, &delModelBtn, &delToneBtn, &folderBtn })
            addAndMakeVisible (b);
        addAndMakeVisible (instrBox);
        instrBox.addItem (juce::String::fromUTF8 ("Ablage: automatisch"), 1);
        instrBox.addItem (juce::String::fromUTF8 ("Ablage: Gitarre"), 2);
        instrBox.addItem (juce::String::fromUTF8 ("Ablage: Bass"), 3);
        instrBox.setSelectedId (1, juce::dontSendNotification);
        instrBox.onChange = [this] { if (mode.getSelectedId() != 5) selectTone (toneList.getSelectedRow()); };
        instrBox.setTooltip (juce::String::fromUTF8 ("In welchen Ordner gespeichert wird: TONE3000 / Gitarre oder Bass / Art (Amp, Pedal, Box …). Automatisch erkennt Bass am Namen."));
        saveBtn.onClick = [this] { saveSelected (nullptr); };
        loadBtn.onClick = [this] { loadMenu(); };
        delModelBtn.onClick = [this] { deleteModel(); };
        delToneBtn.onClick = [this] { deleteTone(); };
        folderBtn.onClick = [this] { openFolder(); };

        info.setJustificationType (juce::Justification::topLeft);
        info.setColour (juce::Label::textColourId, Theme::textDim);
        addAndMakeVisible (info);
        status.setColour (juce::Label::textColourId, Theme::textDim);
        addAndMakeVisible (status);

        addAndMakeVisible (zoomOutBtn);
        addAndMakeVisible (zoomInBtn);
        zoomOutBtn.setTooltip (juce::String::fromUTF8 ("Schrift und Bilder kleiner"));
        zoomInBtn.setTooltip (juce::String::fromUTF8 ("Schrift und Bilder größer"));
        zoomOutBtn.onClick = [this] { setZoom (zoom - 0.2f); };
        zoomInBtn.onClick = [this] { setZoom (zoom + 0.2f); };
        zoom = juce::jlimit (0.8f, 2.4f, (float) UiSettings::props().getDoubleValue ("t3k_zoom", 1.0));
        applyZoom();
        startTimer (300);
        updateLoginUi();
        updateFilterUi();
        if (loggedIn()) reloadTones();
        else setStatus (juce::String::fromUTF8 ("Zuerst Schlüssel eintragen und „Anmelden“ drücken. Gespeicherte Modelle gehen auch ohne Anmeldung (Liste „Gespeichert“)."));
        Tips::set (clientEd, "Dein Schlüssel (Client-ID / Publishable key) von tone3000.com – Einstellungen");
        Tips::set (searchEd, "Suchbegriff eintippen (leer = alles zeigen), dann Enter oder „Suchen“");
        Tips::set (mode, "Was angezeigt wird: Suche, Favoriten, eigene Töne, schon geladene oder offline Gespeicherte");
        Tips::set (kind, "Art des Tons: Full Rig (Amp + Box), Amp, Pedal, Outboard, Box, Raum …");
        Tips::set (toneList, "Gefundene Töne – anklicken, rechts erscheinen die Modelle");
        Tips::set (modelList, "Modelle des gewählten Tons – anklicken zum Speichern oder Laden");
        Tips::apply (*this);
    }

    ~Panel() override
    {
        alive->store (false);
        toneList.setModel (nullptr);
        modelList.setModel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (Theme::bg);
        g.setColour (Theme::panel);
        g.fillRoundedRectangle (toneArea.toFloat(), 6.0f);
        g.fillRoundedRectangle (modelArea.toFloat(), 6.0f);
        g.setColour (Theme::textFaint);
        g.setFont (11.0f);
        g.drawText (juce::String::fromUTF8 ("TÖNE"), toneArea.removeFromTop (16).reduced (8, 0), juce::Justification::centredLeft);
        g.drawText ("MODELLE (Regler-Einstellungen eines Tons)", modelArea.removeFromTop (16).reduced (8, 0), juce::Justification::centredLeft);
        {
            const int tr = toneList.getSelectedRow();
            if (juce::isPositiveAndBelow (tr, (int) tones.size()) && ! picArea.isEmpty())
                drawThumb (g, tones[(size_t) tr].imageUrl, picArea);
        }
        if (loginCode.isNotEmpty())
        {
            g.setColour (Theme::panelHi);
            g.fillRoundedRectangle (codeArea.toFloat(), 8.0f);
            g.setColour (Theme::accent);
            g.setFont (juce::FontOptions (30.0f, juce::Font::bold));
            g.drawText (loginCode, codeArea.withTrimmedLeft (12), juce::Justification::centredLeft);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (10);
        auto top = r.removeFromTop (34);
        title.setBounds (top.removeFromLeft (150));
        link.setBounds (top.removeFromRight (140));
        zoomInBtn.setBounds (top.removeFromRight (44).reduced (2));
        zoomOutBtn.setBounds (top.removeFromRight (44).reduced (2));
        loginBtn.setBounds (top.removeFromRight (130).reduced (2));
        clientEd.setBounds (top.reduced (2));
        r.removeFromTop (4);
        auto row2 = r.removeFromTop (juce::roundToInt (30.0f * juce::jmin (zoom, 1.5f)));
        mode.setBounds (row2.removeFromLeft (210).reduced (2));
        kind.setBounds (row2.removeFromLeft (190).reduced (2));
        searchBtn.setBounds (row2.removeFromRight (100).reduced (2));
        searchEd.setBounds (row2.reduced (2));
        auto row3 = r.removeFromTop (juce::roundToInt (30.0f * juce::jmin (zoom, 1.5f)));
        sortBox.setBounds (row3.removeFromLeft (190).reduced (2));
        sizeBox.setBounds (row3.removeFromLeft (140).reduced (2));
        formatBox.setBounds (row3.removeFromLeft (130).reduced (2));
        verifiedBtn.setBounds (row3.removeFromLeft (150).reduced (2));
        calibratedBtn.setBounds (row3.removeFromLeft (120).reduced (2));
        creatorEd.setBounds (row3.reduced (2));
        r.removeFromTop (6);
        codeArea = {};
        if (loginCode.isNotEmpty()) { codeArea = r.removeFromTop (48); r.removeFromTop (6); }
        status.setBounds (r.removeFromBottom (juce::roundToInt (24.0f * zoom)));
        r.removeFromBottom (4);
        auto bottom = r.removeFromBottom (juce::roundToInt (36.0f * juce::jmin (zoom, 1.5f)));
        auto left = r.removeFromLeft (r.getWidth() / 2 - 4);
        r.removeFromLeft (8);
        toneArea = left;
        modelArea = r;
        toneList.setBounds (left.withTrimmedTop (18).reduced (4));
        auto right = r;
        auto infoArea = right.removeFromBottom (juce::roundToInt (110.0f * zoom));
        picArea = infoArea.removeFromLeft (infoArea.getHeight()).reduced (4);
        info.setBounds (infoArea.reduced (8, 2));
        modelList.setBounds (right.withTrimmedTop (18).reduced (4));
        const int w = bottom.getWidth() / 6;
        instrBox.setBounds (bottom.removeFromLeft (w).reduced (3));
        saveBtn.setBounds (bottom.removeFromLeft (w).reduced (3));
        loadBtn.setBounds (bottom.removeFromLeft (w).reduced (3));
        delModelBtn.setBounds (bottom.removeFromLeft (w).reduced (3));
        delToneBtn.setBounds (bottom.removeFromLeft (w).reduced (3));
        folderBtn.setBounds (bottom.reduced (3));
        repaint();
    }

private:
    // ----- Hilfen
    // Ergebnis an den Haupt-Thread geben; nur ausfuehren, wenn das Fenster noch offen ist.
    // Greift selbst auf keine Mitglieder zu (darf aus Hintergrund-Threads gerufen werden).
    template <typename F> static void post (std::shared_ptr<std::atomic<bool>> a, F f)
    {
        juce::MessageManager::callAsync ([a, f]() mutable
        {
            if (a->load()) f();
        });
    }

    void drawThumb (juce::Graphics& g, const juce::String& url, juce::Rectangle<int> r)
    {
        g.setColour (Theme::panelLo);
        g.fillRoundedRectangle (r.toFloat(), 4.0f);
        if (url.isEmpty()) return;
        auto it = imgs.find (url);
        if (it == imgs.end() && url.startsWith ("file:"))
        {
            imgs[url] = juce::ImageFileFormat::loadFrom (juce::File (url.substring (5)));
            it = imgs.find (url);
        }
        if (it == imgs.end())
        {
            if (pending.insert (url).second) fetchImage (url);
            return;
        }
        if (it->second.isValid())
        {
            g.saveState();
            juce::Path clip; clip.addRoundedRectangle (r.toFloat(), 4.0f);
            g.reduceClipRegion (clip);
            g.drawImage (it->second, r.toFloat(), juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
            g.restoreState();
        }
    }

    void fetchImage (const juce::String& url)
    {
        auto a = alive;
        juce::Thread::launch ([this, a, url]
        {
            juce::Image img;
            auto opt = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs (10000).withNumRedirectsToFollow (5);
            if (auto in = juce::URL (url).createInputStream (opt))
            {
                juce::MemoryBlock mb;
                in->readIntoMemoryBlock (mb);
                if (mb.getSize() > 0 && mb.getSize() < 8 * 1024 * 1024) img = juce::ImageFileFormat::loadFrom (mb.getData(), mb.getSize());
            }
            if (! a->load()) return;
            post (a, [this, url, img] { imgs[url] = img; toneList.repaint(); repaint(); });
        });
    }

    void setZoom (float z)
    {
        zoom = juce::jlimit (0.8f, 2.4f, z);
        UiSettings::props().setValue ("t3k_zoom", (double) zoom);
        UiSettings::props().saveIfNeeded();
        applyZoom();
        resized();
    }

    void applyZoom()
    {
        toneList.setRowHeight (juce::roundToInt (54.0f * zoom));
        modelList.setRowHeight (juce::roundToInt (34.0f * zoom));
        info.setFont (juce::FontOptions (14.0f * zoom));
        status.setFont (juce::FontOptions (13.0f * zoom));
        toneList.updateContent(); modelList.updateContent();
        repaint();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! picArea.contains (e.getPosition())) return;
        const int tr = toneList.getSelectedRow();
        if (! juce::isPositiveAndBelow (tr, (int) tones.size())) return;
        const auto it = imgs.find (tones[(size_t) tr].imageUrl);
        if (it == imgs.end() || ! it->second.isValid()) return;
        struct BigWin : juce::DocumentWindow
        {
            BigWin (const juce::String& n) : juce::DocumentWindow (n, juce::Colour (0xff101214), juce::DocumentWindow::closeButton) {}
            void closeButtonPressed() override { setVisible (false); }
        };
        auto* big = new BigWin (tones[(size_t) tr].title);
        struct Pic : juce::Component
        {
            juce::Image img;
            void paint (juce::Graphics& g) override { g.drawImage (img, getLocalBounds().toFloat(), juce::RectanglePlacement::centred); }
        };
        auto* pic = new Pic();
        pic->img = it->second;
        pic->setSize (juce::jmax (560, juce::jmin (1000, it->second.getWidth())), juce::jmax (420, juce::jmin (800, it->second.getHeight())));
        big->setContentOwned (pic, true);
        big->setUsingNativeTitleBar (true);
        big->setResizable (true, false);
        big->centreWithSize (big->getWidth(), big->getHeight());
        big->setVisible (true);
        bigWindow.reset (big);
    }

    void setStatus (const juce::String& t) { status.setText (t, juce::dontSendNotification); }

    void updateLoginUi()
    {
        loginBtn.setButtonText (loggedIn() ? "Abmelden" : "Anmelden");
        clientEd.setEnabled (! loggedIn());
    }

    // ----- Anmeldung (Geraete-Code)
    void startLogin()
    {
        if (loginCode.isNotEmpty()) { setStatus (juce::String::fromUTF8 ("Anmeldung läuft schon – Code im Browser bestätigen.")); return; }
        const auto cid = clientEd.getText().trim();
        if (cid.isEmpty()) { setStatus (juce::String::fromUTF8 ("Bitte zuerst den Schlüssel (Client-ID) von tone3000.com/api eintragen.")); return; }
        setP ("t3k_client", cid);
        setStatus (juce::String::fromUTF8 ("Hole Anmelde-Code …"));
        auto a = alive;
        juce::Thread::launch ([this, a, cid]
        {
            const auto r = httpCall (kApi + "/oauth/device_authorization", {}, "client_id=" + esc (cid) + "&scope=read", true);
            if (! a->load()) return;
            if (r.status != 200 || ! r.json.hasProperty ("device_code"))
            {
                post (a, [this, st = r.status] { setStatus (juce::String::fromUTF8 ("Anmeldung nicht möglich (Antwort ") + juce::String (st) + juce::String::fromUTF8 ("). Schlüssel prüfen.")); });
                return;
            }
            const auto device = r.json["device_code"].toString();
            const auto user = r.json["user_code"].toString();
            auto uri = r.json["verification_uri_complete"].toString();
            if (uri.isEmpty()) uri = r.json["verification_uri"].toString();
            if (uri.isEmpty()) uri = "https://www.tone3000.com/activate";
            int interval = r.json["interval"].isVoid() ? 5 : (int) r.json["interval"];
            const int expires = r.json["expires_in"].isVoid() ? 600 : (int) r.json["expires_in"];
            post (a, [this, user, uri]
            {
                loginCode = user;
                resized();
                setStatus (juce::String::fromUTF8 ("Seite öffnet sich – dort den Code bestätigen: ") + uri);
                juce::URL (uri).launchInDefaultBrowser();
            });
            const auto until = juce::Time::currentTimeMillis() + (juce::int64) expires * 1000;
            while (a->load() && juce::Time::currentTimeMillis() < until)
            {
                juce::Thread::sleep (interval * 1000);
                if (! a->load()) return;
                const auto t = httpCall (kApi + "/oauth/token", {},
                                         "grant_type=" + esc ("urn:ietf:params:oauth:grant-type:device_code") + "&device_code=" + esc (device)
                                             + "&client_id=" + esc (cid), true);
                if (t.json.hasProperty ("access_token"))
                {
                    {
                        const juce::ScopedLock sl (authLock);
                        setP ("t3k_access", t.json["access_token"].toString());
                        setP ("t3k_refresh", t.json["refresh_token"].toString());
                        setP ("t3k_expires", juce::String (expiryFrom (t.json)));
                    }
                    post (a, [this] { loginCode = {}; updateLoginUi(); resized(); setStatus ("Angemeldet."); reloadTones(); });
                    return;
                }
                const auto err = t.json["error"].toString();
                if (err == "slow_down") interval += 5;
                else if (err == "access_denied" || err == "expired_token")
                {
                    post (a, [this, err] { loginCode = {}; resized(); setStatus (err == "access_denied" ? "Anmeldung abgelehnt." : juce::String::fromUTF8 ("Code abgelaufen – nochmal „Anmelden“.")); });
                    return;
                }
            }
            post (a, [this] { loginCode = {}; resized(); setStatus (juce::String::fromUTF8 ("Code abgelaufen – nochmal „Anmelden“.")); });
        });
    }

    void logout()
    {
        setP ("t3k_access", {}); setP ("t3k_refresh", {}); setP ("t3k_expires", {});
        updateLoginUi();
        allTones.clear(); tones.clear(); models.clear();
        toneList.updateContent(); modelList.updateContent();
        setStatus ("Abgemeldet. Gespeicherte Dateien bleiben erhalten.");
    }

    // ----- Listen laden
    // Werte fuer den Parameter "gears" der TONE3000-Suche (Reihenfolge wie im Auswahlfeld "kind")
    static juce::String gearParam (int kindId)
    {
        const char* g[] = { "", "", "amp-cab", "amp", "pedal", "outboard", "cab", "space", "experimental" };
        return juce::isPositiveAndBelow (kindId, 9) ? juce::String (g[kindId]) : juce::String();
    }

    bool matchesFormat (const ToneRow& t) const
    {
        const auto f = t.format.toLowerCase();
        const auto gl = t.gear.toLowerCase();
        const bool isIr = f == "ir" || f.contains ("wav") || gl == "ir" || gl == "cab";
        const bool isNam = f.isEmpty() || f == "nam";
        switch (formatBox.getSelectedId())
        {
            case 2: return isNam && ! isIr;
            case 3: return isIr;
            default: return isNam || isIr;   // AIDA-X, Proteus usw. kann der NAM Player nicht laden
        }
    }

    bool matchesKind (const ToneRow& t) const
    {
        if (! matchesFormat (t)) return false;
        if (serverFiltered) return true;   // Suche: TONE3000 hat schon nach Art gefiltert
        const auto g = t.gear.toLowerCase().replaceCharacter ('_', ' ').replaceCharacter ('-', ' ');
        switch (kind.getSelectedId())
        {
            case 2: return g.contains ("full") || g.contains ("rig") || g.contains ("amp cab");
            case 3: return g.contains ("amp") && ! g.contains ("full") && ! g.contains ("cab");
            case 4: return g.contains ("pedal") || g.contains ("stomp");
            case 5: return g.contains ("outboard") || g.contains ("studio");
            case 6: return g.contains ("boxen") || g == "ir" || g == "cab" || g.startsWith ("ir ") || g.contains ("impulse") || t.format.toLowerCase().contains ("wav");
            case 7: return g.contains ("space") || g.contains ("raum");
            case 8: return g.contains ("experimental");
            default: return true;
        }
    }

    void updateFilterUi()
    {
        const bool web = mode.getSelectedId() == 1;
        for (auto* c : std::initializer_list<juce::Component*> { &sortBox, &sizeBox, &verifiedBtn, &calibratedBtn, &creatorEd })
            c->setEnabled (web);
    }

    void applyFilter (bool keepSelection = false)
    {
        juce::String selId;
        const int sr = toneList.getSelectedRow();
        if (keepSelection && juce::isPositiveAndBelow (sr, (int) tones.size())) selId = tones[(size_t) sr].id;
        tones.clear();
        for (auto& t : allTones) if (matchesKind (t)) tones.push_back (t);
        toneList.updateContent();
        if (selId.isNotEmpty())
        {
            for (int i = 0; i < (int) tones.size(); ++i)
                if (tones[(size_t) i].id == selId) { juce::SparseSet<int> one; one.addRange ({ i, i + 1 }); toneList.setSelectedRows (one, juce::dontSendNotification); break; }
        }
        else
        {
            models.clear();
            modelList.updateContent(); toneList.deselectAllRows();
            updateInfo();
        }
        juce::String s = juce::String ((int) tones.size()) + juce::String::fromUTF8 (" Töne");
        if (totalCount > 0 && (serverFiltered || ! (kind.getSelectedId() > 1))) s = juce::String ((int) allTones.size()) + " von " + juce::String (totalCount) + juce::String::fromUTF8 (" Tönen");
        else if (kind.getSelectedId() > 1 || formatBox.getSelectedId() > 1) s += " (gefiltert)";
        if (hasMore) s += juce::String::fromUTF8 (" – mehr beim Scrollen");
        setStatus (s);
    }

    void searchNow() { reloadTones(); }

    // Suche wie auf tone3000.com: ohne Suchbegriff werden alle Toene gezeigt (sortiert nach Auswahl)
    juce::String buildSearchUrl() const
    {
        const auto q = searchEd.getText().trim();
        juce::String u = "/tones/search?page_size=25";
        if (q.isNotEmpty()) u << "&query=" << esc (q);
        const char* sorts[] = { "", "best-match", "trending", "newest", "oldest", "downloads-all-time" };
        int so = juce::jlimit (1, 5, sortBox.getSelectedId());
        if (so == 1 && q.isEmpty()) so = 2;   // "passend" braucht einen Suchbegriff
        u << "&sort=" << sorts[so];
        if (auto g = gearParam (kind.getSelectedId()); g.isNotEmpty()) u << "&gears=" << g;
        const char* sizes[] = { "", "", "standard", "lite", "feather", "nano", "custom" };
        if (sizeBox.getSelectedId() > 1) u << "&sizes=" << sizes[juce::jlimit (1, 6, sizeBox.getSelectedId())];
        if (formatBox.getSelectedId() == 2) u << "&format=nam";
        if (formatBox.getSelectedId() == 3) u << "&format=ir";
        if (verifiedBtn.getToggleState()) u << "&verified=true";
        if (calibratedBtn.getToggleState()) u << "&calibrated=true";
        if (auto c = creatorEd.getText().trim(); c.isNotEmpty()) u << "&creators=" << esc (c.removeCharacters (" "));
        return u;
    }

    void reloadTones()
    {
        const int m = mode.getSelectedId();
        serverFiltered = false;
        if (m == 5) { loadLocalTones(); return; }
        if (! loggedIn()) { setStatus ("Zum Durchsuchen bitte anmelden."); return; }
        if (m == 1) { serverFiltered = true; fetchTones (buildSearchUrl(), true); return; }
        // eigene Listen: Suchbegriff und Art gibt TONE3000 hier nur einfach (ein Wert) mit
        const char* paths[] = { "", "", "/tones/favorited?page_size=100", "/tones/created?page_size=100", "/tones/downloaded?page_size=100" };
        juce::String u = paths[juce::jlimit (2, 4, m)];
        if (auto q = searchEd.getText().trim(); q.isNotEmpty()) u << "&query=" << esc (q);
        fetchTones (u, true);
    }

    void fetchTones (const juce::String& path, bool paged)
    {
        baseUrl = path; pagedList = paged; nextPage = 1; hasMore = false; totalCount = 0; loading = false;
        ++reqTicket;
        allTones.clear();
        applyFilter();
        fetchPage();
    }

    void fetchPage()
    {
        if (loading) return;
        loading = true;
        setStatus (juce::String::fromUTF8 ("Lade …"));
        const int ticket = reqTicket.load();
        const auto url = pagedList ? baseUrl + (baseUrl.contains ("?") ? "&page=" : "?page=") + juce::String (nextPage) : baseUrl;
        auto a = alive;
        juce::Thread::launch ([this, a, url, ticket]
        {
            const auto r = apiGet (url);
            if (! a->load()) return;
            std::vector<ToneRow> rows;
            auto arr = r.json.isArray() ? r.json : r.json["data"];
            if (auto* ar = arr.getArray())
                for (auto& t : *ar)
                {
                    ToneRow row;
                    row.id = t["id"].toString();
                    row.title = t["title"].toString();
                    row.gear = t["gear"].toString();
                    row.format = t["format"].toString();
                    row.creator = userName (t["user"]);
                    if (auto* im = t["images"].getArray()) if (im->size() > 0) row.imageUrl = (*im)[0].toString();
                    row.downloads = (int) t["downloads_count"];
                    if (row.id.isNotEmpty()) rows.push_back (row);
                }
            const int st = r.status;
            const int total = r.json.hasProperty ("total") ? (int) r.json["total"] : -1;
            const int pages = r.json.hasProperty ("total_pages") ? (int) r.json["total_pages"] : 1;
            post (a, [this, rows, st, ticket, total, pages]
            {
                if (ticket != reqTicket.load()) return;
                loading = false;
                if (st != 200) hasMore = false;   // nicht im Takt weiter anfragen
                if (st == 401 || st == 403) { setStatus (juce::String::fromUTF8 ("Keine Berechtigung – bitte neu anmelden.")); return; }
                if (st == 429) { setStatus (juce::String::fromUTF8 ("TONE3000 bremst gerade (zu viele Anfragen) – kurz warten, dann neu suchen.")); return; }
                if (st != 200) { setStatus ("Keine Verbindung oder Fehler (" + juce::String (st) + ")."); return; }
                for (auto& t : rows)
                {
                    bool dup = false;
                    for (auto& e : allTones) if (e.id == t.id) { dup = true; break; }
                    if (! dup) allTones.push_back (t);
                }
                if (total >= 0) totalCount = total;
                hasMore = pagedList && ! rows.empty() && nextPage < pages && nextPage < 60;
                ++nextPage;
                applyFilter (true);
                // gefiltert: weiter nachladen, bis die Liste halbwegs voll ist
                if (hasMore && (int) tones.size() < 20) fetchPage();
            });
        });
    }

    void loadLocalTones()
    {
        allTones.clear(); tones.clear(); models.clear(); hasMore = false; totalCount = 0; ++reqTicket;
        for (bool ir : { false, true })
        {
            const auto base = baseFolder (proc, ir);
            for (auto& d : base.findChildFiles (juce::File::findDirectories, true))
            {
                if (d.findChildFiles (juce::File::findFiles, false, "*.nam;*.wav;*.aif;*.aiff").isEmpty()) continue;   // nur Ordner mit Modellen
                const auto rel = d.getParentDirectory().getRelativePathFrom (base).replaceCharacter ('\\', '/');
                ToneRow t; t.id = d.getFullPathName(); t.title = d.getFileName();
                t.gear = rel.isEmpty() || rel == "." ? (ir ? "IR" : "NAM") : rel.replace ("/", "  /  ");
                t.localDir = d;
                if (d.getChildFile ("bild.png").existsAsFile()) t.imageUrl = "file:" + d.getChildFile ("bild.png").getFullPathName();
                allTones.push_back (t);
            }
        }
        applyFilter();
        setStatus (juce::String ((int) tones.size()) + juce::String::fromUTF8 (" gespeicherte Töne (offline)"));
    }

    void selectTone (int toneRow)
    {
        models.clear();
        modelList.updateContent();
        if (! juce::isPositiveAndBelow (toneRow, (int) tones.size())) { updateInfo(); return; }
        const auto t = tones[(size_t) toneRow];
        if (t.localDir != juce::File())
        {
            for (auto& f : t.localDir.findChildFiles (juce::File::findFiles, false, "*.nam;*.wav;*.aif;*.aiff"))
            {
                if (f.getFileName().startsWith (".")) continue;
                ModelRow m; m.name = f.getFileNameWithoutExtension(); m.file = f; m.saved = true;
                models.push_back (m);
            }
            modelList.updateContent();
            if (! models.empty()) modelList.selectRow (0);
            updateInfo();
            return;
        }
        setStatus (juce::String::fromUTF8 ("Lade Modelle …"));
        const int ticket = ++modelTicket;
        auto a = alive;
        const auto gl = t.gear.toLowerCase().trim();
        const bool irTone = gl == "ir" || gl.startsWith ("ir ") || gl.contains ("impulse") || t.format.containsIgnoreCase ("wav");
        juce::Thread::launch ([this, a, t, ticket, irTone]
        {
            const auto r = apiGet ("/models?tone_id=" + esc (t.id) + "&page_size=100");
            if (! a->load()) return;
            std::vector<ModelRow> rows;
            auto arr = r.json.isArray() ? r.json : r.json["data"];
            if (auto* ar = arr.getArray())
                for (auto& m : *ar)
                {
                    ModelRow mr;
                    mr.id = m["id"].toString();
                    mr.name = m["name"].toString();
                    mr.url = m["model_url"].toString();
                    if (mr.name.isEmpty()) mr.name = "Modell " + mr.id;
                    rows.push_back (mr);
                }
            const int st = r.status;
            post (a, [this, rows, st, ticket, t, irTone]() mutable
            {
                if (ticket != modelTicket.load()) return;
                for (auto& m : rows)
                {
                    auto ext = extOfUrl (m.url);
                    if (irTone && ext == ".nam" && ! m.url.containsIgnoreCase (".nam")) ext = ".wav";
                    m.file = toneFolder (proc, isIrFile (juce::File ("x" + ext)) || irTone, t.title, t.gear, instrBox.getSelectedId() - 1).getChildFile (cleanName (m.name) + ext);
                    m.saved = m.file.existsAsFile();
                }
                models = rows;
                modelList.updateContent(); modelList.repaint();
                if (! models.empty()) modelList.selectRow (0);
                updateInfo();
                setStatus (st == 200 ? juce::String ((int) models.size()) + " Modelle" : "Fehler beim Laden der Modelle (" + juce::String (st) + ")");
            });
        });
    }

    void updateInfo()
    {
        const int tr = toneList.getSelectedRow();
        juce::String s;
        if (juce::isPositiveAndBelow (tr, (int) tones.size()))
        {
            const auto& t = tones[(size_t) tr];
            s << t.title << "\n" << t.gear << (t.format.isNotEmpty() ? juce::String::fromUTF8 ("  ·  ") + t.format : juce::String())
              << (t.creator.isNotEmpty() ? juce::String::fromUTF8 ("  ·  von ") + t.creator : juce::String());
        }
        info.setText (s, juce::dontSendNotification);
        repaint (picArea);
        const bool offline = mode.getSelectedId() == 5;
        const int mr = modelList.getSelectedRow();
        const bool has = juce::isPositiveAndBelow (mr, (int) models.size());
        saveBtn.setEnabled (has && ! models[(size_t) mr].saved && ! offline);
        loadBtn.setEnabled (has);
        delModelBtn.setEnabled (has && models[(size_t) mr].saved);
        delToneBtn.setEnabled (juce::isPositiveAndBelow (tr, (int) tones.size()));
    }

    // ----- Speichern / Laden / Loeschen
    void saveSelected (std::function<void (juce::File)> done)
    {
        const int mr = modelList.getSelectedRow();
        if (! juce::isPositiveAndBelow (mr, (int) models.size())) return;
        auto m = models[(size_t) mr];
        if (m.file.existsAsFile()) { if (done) done (m.file); return; }
        if (m.url.isEmpty()) { setStatus (juce::String::fromUTF8 ("Für dieses Modell gibt es keine Download-Adresse.")); return; }
        setStatus ("Lade herunter: " + m.name + juce::String::fromUTF8 (" …"));
        auto a = alive;
        juce::Thread::launch ([this, a, m, done, mr]() mutable
        {
            ensureFresh();
            juce::MemoryBlock data;
            int httpStatus = 0;
            for (int attempt = 0; attempt < 2 && data.isEmpty(); ++attempt)
            {
                // Anfrage mit Anmeldung; Weiterleitung selbst behandeln, weil Speicher-Server (z. B. S3)
                // einen mitgeschickten Bearer-Schluessel ablehnen.
                const auto tok = getP ("t3k_access");
                juce::StringPairArray hdrs;
                auto opt = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                               .withConnectionTimeoutMs (20000)
                               .withExtraHeaders ("Authorization: Bearer " + tok + "\r\n")
                               .withStatusCode (&httpStatus).withResponseHeaders (&hdrs).withNumRedirectsToFollow (0);
                if (auto in = juce::URL (m.url).createInputStream (opt))
                {
                    if (httpStatus == 200) in->readIntoMemoryBlock (data);
                    else if (httpStatus >= 300 && httpStatus < 400)
                    {
                        juce::String loc;
                        for (auto& k : hdrs.getAllKeys()) if (k.equalsIgnoreCase ("location")) loc = hdrs[k].trim();
                        if (loc.isNotEmpty())
                        {
                            if (loc.startsWithChar ('/')) loc = "https://www.tone3000.com" + loc;
                            auto opt2 = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                                            .withConnectionTimeoutMs (30000).withStatusCode (&httpStatus).withNumRedirectsToFollow (5);
                            if (auto in2 = juce::URL (loc).createInputStream (opt2))
                                if (httpStatus == 200) in2->readIntoMemoryBlock (data);
                        }
                    }
                }
                if (httpStatus == 401 && attempt == 0) refreshTokens (tok);
                else break;
            }
            // Dateityp am Inhalt erkennen (die Adresse hat oft keine Endung)
            auto target = m.file;
            if (data.getSize() >= 4)
            {
                const auto* b = static_cast<const char*> (data.getData());
                const bool riff = std::memcmp (b, "RIFF", 4) == 0, form = std::memcmp (b, "FORM", 4) == 0;
                if ((riff || form) && ! isIrFile (target)) target = target.withFileExtension (riff ? "wav" : "aif");
                else if (b[0] == '{' && ! target.hasFileExtension ("nam")) target = target.withFileExtension ("nam");
            }
            bool ok = false;
            if (data.getSize() > 16 && target.getParentDirectory().createDirectory().wasOk())
                ok = target.replaceWithData (data.getData(), data.getSize());
            if (! a->load()) return;
            m.file = target;
            post (a, [this, ok, httpStatus, m, done, mr]
            {
                if (! ok) { setStatus ("Download fehlgeschlagen (Antwort " + juce::String (httpStatus) + ")."); return; }
                if (juce::isPositiveAndBelow (mr, (int) models.size()) && models[(size_t) mr].id == m.id)
                {
                    models[(size_t) mr].saved = true;
                    models[(size_t) mr].file = m.file;
                }
                modelList.repaint(); updateInfo();
                setStatus ("Gespeichert: " + m.file.getFileName());
                // Bild des Tons mit ablegen, damit es auch offline zu sehen ist
                const int tr = toneList.getSelectedRow();
                if (juce::isPositiveAndBelow (tr, (int) tones.size()))
                {
                    const auto pic = m.file.getParentDirectory().getChildFile ("bild.png");
                    const auto it = imgs.find (tones[(size_t) tr].imageUrl);
                    if (! pic.existsAsFile() && it != imgs.end() && it->second.isValid())
                    {
                        juce::FileOutputStream os (pic);
                        if (os.openedOk()) juce::PNGImageFormat().writeImageToStream (it->second, os);
                    }
                }
                if (done) done (m.file);
            });
        });
    }

    void loadMenu()
    {
        const int mr = modelList.getSelectedRow();
        if (! juce::isPositiveAndBelow (mr, (int) models.size())) return;
        const auto& m = models[(size_t) mr];
        const bool ir = isIrFile (m.file);
        juce::PopupMenu menu;
        if (! ir)
        {
            menu.addSectionHeader (juce::String::fromUTF8 ("Laden in …"));
            for (int l = 0; l < 3; ++l) menu.addItem (100 + l, juce::String::fromUTF8 ("Split-Rack: NAM ") + juce::String (l + 1));
            menu.addItem (200, juce::String::fromUTF8 ("Block-Editor: gewählter Block (Nr. ") + juce::String (currentSlot() + 1) + ")");
        }
        else
        {
            for (int l = 0; l < 3; ++l)
            {
                juce::PopupMenu sub;
                for (int b = 0; b < 4; ++b) sub.addItem (300 + l * 10 + b, "Box " + juce::String (b + 1));
                menu.addSubMenu (juce::String::fromUTF8 ("Split-Rack: NAM ") + juce::String (l + 1) + juce::String::fromUTF8 (" – IR"), sub);
            }
            juce::PopupMenu sub;
            for (int b = 0; b < 4; ++b) sub.addItem (400 + b, "Box " + juce::String (b + 1));
            menu.addSubMenu (juce::String::fromUTF8 ("Block-Editor: gewählter IR-Loader (Nr. ") + juce::String (currentSlot() + 1) + ")", sub);
        }
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&loadBtn), [this, safe = juce::Component::SafePointer<Panel> (this)] (int r)
        {
            if (r == 0 || safe == nullptr) return;
            saveSelected ([this, safe, r] (juce::File f)
            {
                if (safe == nullptr) return;
                juce::String err;
                bool ok = false;
                if (r >= 100 && r < 103) ok = proc.loadSplitNam (r - 100, f, err);
                else if (r == 200) ok = proc.loadSlotFile (currentSlot(), f, err);
                else if (r >= 300 && r < 400) ok = proc.loadSplitIr ((r - 300) / 10, (r - 300) % 10, f, err);
                else if (r >= 400) ok = proc.loadSlotIr (currentSlot(), r - 400, f, err);
                setStatus (ok ? "Geladen: " + f.getFileName() : "Fehler: " + err);
                if (ok && onLoaded) onLoaded();
            });
        });
    }

    void deleteModel()
    {
        const int mr = modelList.getSelectedRow();
        if (! juce::isPositiveAndBelow (mr, (int) models.size())) return;
        const auto f = models[(size_t) mr].file;
        juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon)
                                          .withTitle (juce::String::fromUTF8 ("Löschen")).withMessage (juce::String::fromUTF8 ("Datei „") + f.getFileName() + juce::String::fromUTF8 ("“ von der Platte löschen?"))
                                          .withButton (juce::String::fromUTF8 ("Löschen")).withButton ("Abbrechen").withAssociatedComponent (this),
                                      [this, safe = juce::Component::SafePointer<Panel> (this), f] (int res)
        {
            if (safe == nullptr || res != 1) return;
            const bool ok = f.moveToTrash() || f.deleteFile();
            afterDelete (ok, f);
        });
    }

    void afterDelete (bool ok, const juce::File& f)
    {
        if (! ok) { setStatus (juce::String::fromUTF8 ("Konnte nicht löschen: ") + f.getFileName()); return; }
        if (mode.getSelectedId() == 5) selectTone (toneList.getSelectedRow());
        else for (auto& m : models) if (m.file == f) m.saved = false;
        modelList.repaint(); updateInfo();
        setStatus (juce::String::fromUTF8 ("Gelöscht: ") + f.getFileName());
    }

    void deleteTone()
    {
        const int tr = toneList.getSelectedRow();
        if (! juce::isPositiveAndBelow (tr, (int) tones.size())) return;
        const auto t = tones[(size_t) tr];
        std::vector<juce::File> dirs;
        if (t.localDir != juce::File()) dirs.push_back (t.localDir);
        else for (bool ir : { false, true })
        {
            for (const auto& d : { toneFolder (proc, ir, t.title, t.gear, instrBox.getSelectedId() - 1),
                                   toneFolder (proc, ir, t.title, t.gear, 0),
                                   baseFolder (proc, ir).getChildFile (cleanName (t.title)) })   // alte Ablage ohne Unterordner
            {
                bool known = false;
                for (auto& e : dirs) if (e == d) known = true;
                if (! known && d.isDirectory()) dirs.push_back (d);
            }
        }
        if (dirs.empty()) { setStatus ("Von diesem Ton ist nichts gespeichert."); return; }
        juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon)
                                          .withTitle (juce::String::fromUTF8 ("Löschen")).withMessage (juce::String::fromUTF8 ("Alle gespeicherten Modelle von „") + t.title + juce::String::fromUTF8 ("“ löschen?"))
                                          .withButton (juce::String::fromUTF8 ("Alle löschen")).withButton ("Abbrechen").withAssociatedComponent (this),
                                      [this, safe = juce::Component::SafePointer<Panel> (this), dirs] (int res)
        {
            if (safe == nullptr || res != 1) return;
            bool ok = true;
            for (auto& d : dirs) ok = (d.moveToTrash() || d.deleteRecursively()) && ok;
            if (mode.getSelectedId() == 5) loadLocalTones(); else { for (auto& m : models) m.saved = false; modelList.repaint(); updateInfo(); }
            setStatus (ok ? juce::String::fromUTF8 ("Ton gelöscht.") : juce::String::fromUTF8 ("Nicht alles konnte gelöscht werden."));
        });
    }

    void openFolder()
    {
        baseFolder (proc, false).revealToUser();
    }

    // ----- ListBoxModel (Toene)
    int getNumRows() override { return (int) tones.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override
    {
        if (! juce::isPositiveAndBelow (row, (int) tones.size())) return;
        const auto& t = tones[(size_t) row];
        if (sel) { g.setColour (Theme::accent.withAlpha (0.25f)); g.fillRect (0, 0, w, h); }
        const int th = h - 8;
        drawThumb (g, t.imageUrl, juce::Rectangle<int> (6, 4, th, th));
        const int tx = th + 14;
        g.setColour (Theme::text);
        g.setFont (juce::FontOptions (14.0f * zoom, juce::Font::bold));
        g.drawText (t.title, tx, h / 10, w - tx - juce::roundToInt (80.0f * zoom), h * 2 / 5, juce::Justification::centredLeft, true);
        g.setColour (Theme::textDim);
        g.setFont (11.5f * zoom);
        g.drawText (t.gear + (t.creator.isNotEmpty() ? juce::String::fromUTF8 ("  ·  ") + t.creator : juce::String()), tx, h / 2, w - tx - 10, h * 2 / 5, juce::Justification::centredLeft, true);
        if (t.downloads > 0)
        {
            g.setColour (Theme::textFaint);
            g.drawText (juce::String (t.downloads) + juce::String::fromUTF8 (" ↓"), w - juce::roundToInt (76.0f * zoom), h / 10, juce::roundToInt (70.0f * zoom), h * 2 / 5, juce::Justification::centredRight);
        }
    }
    void selectedRowsChanged (int row) override { selectTone (row); }

    struct ModelModel : juce::ListBoxModel
    {
        Panel* owner = nullptr;
        int getNumRows() override { return owner ? (int) owner->models.size() : 0; }
        void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override
        {
            if (! owner || ! juce::isPositiveAndBelow (row, (int) owner->models.size())) return;
            const auto& m = owner->models[(size_t) row];
            if (sel) { g.setColour (Theme::accent.withAlpha (0.25f)); g.fillRect (0, 0, w, h); }
            g.setColour (Theme::text);
            g.setFont (13.0f * owner->zoom);
            const int rw = juce::roundToInt (110.0f * owner->zoom);
            g.drawText (m.name, 8, 0, w - rw - 8, h, juce::Justification::centredLeft, true);
            g.setColour (m.saved ? Theme::good : Theme::textFaint);
            g.drawText (m.saved ? juce::String::fromUTF8 ("✓ gespeichert") : juce::String::fromUTF8 ("nur online"), w - rw, 0, rw - 6, h, juce::Justification::centredRight);
        }
        void selectedRowsChanged (int) override { if (owner) owner->updateInfo(); }
        void listBoxItemDoubleClicked (int, const juce::MouseEvent&) override { if (owner) owner->loadMenu(); }
    };

    void timerCallback() override
    {
        if (! hasMore || loading || tones.empty()) return;
        const int last = toneList.getRowContainingPosition (10, toneList.getHeight() - 2);
        if (last < 0 || last >= (int) tones.size() - 4) fetchPage();
    }

    TitanProcessor& proc;
    std::function<int()> currentSlot;
    std::function<void()> onLoaded;
    std::shared_ptr<std::atomic<bool>> alive;
    std::atomic<int> reqTicket { 0 }, modelTicket { 0 };

    juce::Label title, info, status;
    juce::HyperlinkButton link;
    juce::TextEditor clientEd, searchEd;
    juce::TextButton loginBtn { "Anmelden" }, searchBtn { "Suchen" };
    juce::TextButton saveBtn { "Speichern" }, loadBtn { juce::String::fromUTF8 ("Laden in … ▾") },
        delModelBtn { juce::String::fromUTF8 ("Modell löschen") }, delToneBtn { juce::String::fromUTF8 ("Ton löschen") },
        folderBtn { "Ordner zeigen" };
    juce::ComboBox mode, instrBox;
    juce::ListBox toneList, modelList;
    ModelModel modelModel;
    std::map<juce::String, juce::Image> imgs;
    std::set<juce::String> pending;
    std::vector<ToneRow> allTones, tones;
    std::unique_ptr<juce::DocumentWindow> bigWindow;
    float zoom = 1.0f;
    juce::TextButton zoomOutBtn { "A-" }, zoomInBtn { "A+" };
    juce::String baseUrl;
    bool pagedList = false, hasMore = false, loading = false;
    int nextPage = 1, totalCount = 0;
    std::vector<ModelRow> models;
    juce::ComboBox kind, sortBox, sizeBox, formatBox;
    juce::ToggleButton verifiedBtn { juce::String::fromUTF8 ("Nur geprüfte") }, calibratedBtn { "Kalibriert" };
    juce::TextEditor creatorEd;
    bool serverFiltered = false;
    juce::String loginCode;
    juce::Rectangle<int> toneArea, modelArea, codeArea, picArea;
};

class Win : public juce::DocumentWindow
{
public:
    Win (TitanProcessor& p, std::function<int()> s, std::function<void()> l)
        : juce::DocumentWindow (juce::String::fromUTF8 ("NAM Player – TONE3000 (Amps, Effekte, IRs laden)"), juce::Colour (0xff1b1d22), juce::DocumentWindow::closeButton)
    {
        setContentOwned (new Panel (p, std::move (s), std::move (l)), true);
        setUsingNativeTitleBar (true);
        setAlwaysOnTop (false);
        setResizable (true, false);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
        toFront (true);
    }
    void closeButtonPressed() override { delete this; }
    Tips::RaiseOnClick raise { *this };
};

juce::Component::SafePointer<Win> instanceWin;
} // namespace

std::unique_ptr<juce::Component> createPanelForTest (TitanProcessor& p)
{
    return std::make_unique<Panel> (p, [] { return 0; }, [] {});
}

void close()
{
    if (instanceWin != nullptr) delete instanceWin.getComponent();
}

void show (TitanProcessor& p, std::function<int()> currentSlot, std::function<void()> onLoaded)
{
    if (instanceWin != nullptr) { instanceWin->toFront (true); return; }
    instanceWin = new Win (p, std::move (currentSlot), std::move (onLoaded));
}
} // namespace dtm::Tone3000
