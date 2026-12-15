#include "Tone3000Window.h"
#include "LookAndFeel.h"
#include "UiSettings.h"
#include "../PluginProcessor.h"
#include <atomic>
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

bool refreshTokens()
{
    const juce::ScopedLock sl (authLock);
    const auto rt = getP ("t3k_refresh");
    if (rt.isEmpty()) return false;
    const auto r = httpCall (kApi + "/oauth/token", {}, "grant_type=refresh_token&refresh_token=" + juce::URL::addEscapeChars (rt, true)
                                                          + "&client_id=" + juce::URL::addEscapeChars (getP ("t3k_client"), true), true);
    if (r.status != 200 || ! r.json.hasProperty ("access_token")) { setP ("t3k_access", {}); setP ("t3k_refresh", {}); return false; }
    setP ("t3k_access", r.json["access_token"].toString());
    if (r.json.hasProperty ("refresh_token")) setP ("t3k_refresh", r.json["refresh_token"].toString());
    setP ("t3k_expires", juce::String (juce::Time::currentTimeMillis() + (juce::int64) ((double) r.json["expires_in"] * 1000.0) - 30000));
    return true;
}

bool loggedIn() { return getP ("t3k_access").isNotEmpty() || getP ("t3k_refresh").isNotEmpty(); }

Reply apiGet (const juce::String& urlOrPath)
{
    if (getP ("t3k_access").isEmpty() || juce::Time::currentTimeMillis() > getP ("t3k_expires").getLargeIntValue())
        refreshTokens();
    const auto url = urlOrPath.startsWith ("http") ? urlOrPath : kApi + urlOrPath;
    auto r = httpCall (url, getP ("t3k_access"));
    if (r.status == 401 && refreshTokens()) r = httpCall (url, getP ("t3k_access"));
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
        setSize (980, 600);

        title.setText ("TONE3000", juce::dontSendNotification);
        title.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        title.setColour (juce::Label::textColourId, Theme::accent);
        addAndMakeVisible (title);
        addAndMakeVisible (link);
        link.setButtonText ("tone3000.com");
        link.setURL (juce::URL ("https://www.tone3000.com"));

        clientEd.setTextToShowWhenEmpty ("Schlüssel (Client-ID) von tone3000.com/api", Theme::textFaint);
        clientEd.setText (getP ("t3k_client"), false);
        clientEd.onTextChange = [this] { setP ("t3k_client", clientEd.getText().trim()); };
        addAndMakeVisible (clientEd);

        addAndMakeVisible (loginBtn);
        loginBtn.onClick = [this] { loggedIn() ? logout() : startLogin(); };

        for (auto n : { "Beliebt", "Neu", "Meine Favoriten", "Meine eigenen", "Schon geladen", "Gespeichert (offline)" })
            mode.addItem (juce::String::fromUTF8 (n), mode.getNumItems() + 1);
        mode.setSelectedId (1, juce::dontSendNotification);
        mode.onChange = [this] { reloadTones(); };
        addAndMakeVisible (mode);

        for (auto n : { "Alle Arten", "Full Rig", "Amp", "Pedal", "Outboard / Studio", "IR (Boxen)" })
            kind.addItem (juce::String::fromUTF8 (n), kind.getNumItems() + 1);
        kind.setSelectedId (1, juce::dontSendNotification);
        kind.onChange = [this] { applyFilter(); };
        addAndMakeVisible (kind);

        searchEd.setTextToShowWhenEmpty ("Suchen (z. B. Marshall, Fender, Boost) …", Theme::textFaint);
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

        updateLoginUi();
        if (loggedIn()) reloadTones();
        else setStatus ("Zuerst Schlüssel eintragen und „Anmelden“ drücken. Gespeicherte Modelle gehen auch ohne Anmeldung (Liste „Gespeichert“).");
    }

    ~Panel() override { alive->store (false); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (Theme::bg);
        g.setColour (Theme::panel);
        g.fillRoundedRectangle (toneArea.toFloat(), 6.0f);
        g.fillRoundedRectangle (modelArea.toFloat(), 6.0f);
        g.setColour (Theme::textFaint);
        g.setFont (11.0f);
        g.drawText ("TÖNE", toneArea.removeFromTop (16).reduced (8, 0), juce::Justification::centredLeft);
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
        link.setBounds (top.removeFromRight (110));
        loginBtn.setBounds (top.removeFromRight (130).reduced (2));
        clientEd.setBounds (top.reduced (2));
        r.removeFromTop (4);
        auto row2 = r.removeFromTop (30);
        mode.setBounds (row2.removeFromLeft (200).reduced (2));
        kind.setBounds (row2.removeFromLeft (170).reduced (2));
        searchBtn.setBounds (row2.removeFromRight (100).reduced (2));
        searchEd.setBounds (row2.reduced (2));
        r.removeFromTop (6);
        codeArea = {};
        if (loginCode.isNotEmpty()) { codeArea = r.removeFromTop (48); r.removeFromTop (6); }
        status.setBounds (r.removeFromBottom (24));
        r.removeFromBottom (4);
        auto bottom = r.removeFromBottom (36);
        auto left = r.removeFromLeft (r.getWidth() / 2 - 4);
        r.removeFromLeft (8);
        toneArea = left;
        modelArea = r;
        toneList.setBounds (left.withTrimmedTop (18).reduced (4));
        auto right = r;
        auto infoArea = right.removeFromBottom (110);
        picArea = infoArea.removeFromLeft (110).reduced (4);
        info.setBounds (infoArea.reduced (8, 2));
        modelList.setBounds (right.withTrimmedTop (18).reduced (4));
        const int w = bottom.getWidth() / 5;
        saveBtn.setBounds (bottom.removeFromLeft (w).reduced (3));
        loadBtn.setBounds (bottom.removeFromLeft (w).reduced (3));
        delModelBtn.setBounds (bottom.removeFromLeft (w).reduced (3));
        delToneBtn.setBounds (bottom.removeFromLeft (w).reduced (3));
        folderBtn.setBounds (bottom.reduced (3));
        repaint();
    }

private:
    // ----- Hilfen
    template <typename F> void onMain (F f)
    {
        auto a = alive;
        juce::MessageManager::callAsync ([this, a, f]() mutable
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
            onMain ([this, url, img] { imgs[url] = img; toneList.repaint(); repaint(); });
        });
    }

    void setStatus (const juce::String& t) { status.setText (juce::String::fromUTF8 (t.toRawUTF8()), juce::dontSendNotification); }

    void updateLoginUi()
    {
        loginBtn.setButtonText (loggedIn() ? "Abmelden" : "Anmelden");
        clientEd.setEnabled (! loggedIn());
    }

    // ----- Anmeldung (Geraete-Code)
    void startLogin()
    {
        const auto cid = clientEd.getText().trim();
        if (cid.isEmpty()) { setStatus ("Bitte zuerst den Schlüssel (Client-ID) von tone3000.com/api eintragen."); return; }
        setP ("t3k_client", cid);
        setStatus ("Hole Anmelde-Code …");
        auto a = alive;
        juce::Thread::launch ([this, a, cid]
        {
            const auto r = httpCall (kApi + "/oauth/device_authorization", {}, "client_id=" + esc (cid) + "&scope=read", true);
            if (! a->load()) return;
            if (r.status != 200 || ! r.json.hasProperty ("device_code"))
            {
                onMain ([this, st = r.status] { setStatus ("Anmeldung nicht möglich (Antwort " + juce::String (st) + "). Schlüssel prüfen."); });
                return;
            }
            const auto device = r.json["device_code"].toString();
            const auto user = r.json["user_code"].toString();
            auto uri = r.json["verification_uri_complete"].toString();
            if (uri.isEmpty()) uri = r.json["verification_uri"].toString();
            if (uri.isEmpty()) uri = "https://www.tone3000.com/activate";
            int interval = r.json["interval"].isVoid() ? 5 : (int) r.json["interval"];
            const int expires = r.json["expires_in"].isVoid() ? 600 : (int) r.json["expires_in"];
            onMain ([this, user, uri]
            {
                loginCode = user;
                resized();
                setStatus ("Seite öffnet sich – dort den Code bestätigen: " + uri);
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
                        setP ("t3k_expires", juce::String (juce::Time::currentTimeMillis() + (juce::int64) ((double) t.json["expires_in"] * 1000.0) - 30000));
                    }
                    onMain ([this] { loginCode = {}; updateLoginUi(); resized(); setStatus ("Angemeldet."); reloadTones(); });
                    return;
                }
                const auto err = t.json["error"].toString();
                if (err == "slow_down") interval += 5;
                else if (err == "access_denied" || err == "expired_token")
                {
                    onMain ([this, err] { loginCode = {}; resized(); setStatus (err == "access_denied" ? "Anmeldung abgelehnt." : "Code abgelaufen – nochmal „Anmelden“."); });
                    return;
                }
            }
            onMain ([this] { loginCode = {}; resized(); setStatus ("Code abgelaufen – nochmal „Anmelden“."); });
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
    bool matchesKind (const ToneRow& t) const
    {
        const auto g = t.gear.toLowerCase().replaceCharacter ('_', ' ').replaceCharacter ('-', ' ');
        switch (kind.getSelectedId())
        {
            case 2: return g.contains ("full") || g.contains ("rig");
            case 3: return g.contains ("amp") && ! g.contains ("full");
            case 4: return g.contains ("pedal") || g.contains ("stomp");
            case 5: return g.contains ("outboard") || g.contains ("studio");
            case 6: return g == "ir" || g.startsWith ("ir ") || g.contains ("impulse") || t.format.toLowerCase().contains ("wav");
            default: return true;
        }
    }

    void applyFilter()
    {
        tones.clear();
        for (auto& t : allTones) if (matchesKind (t)) tones.push_back (t);
        models.clear();
        toneList.updateContent(); modelList.updateContent(); toneList.deselectAllRows();
        updateInfo();
        setStatus (juce::String ((int) tones.size()) + " Töne" + (kind.getSelectedId() > 1 ? " (gefiltert)" : ""));
    }

    void searchNow()
    {
        if (! loggedIn()) { setStatus ("Zum Suchen bitte anmelden."); return; }
        const auto q = searchEd.getText().trim();
        if (q.isEmpty()) { reloadTones(); return; }
        fetchTones ("/tones/search?query=" + esc (q) + "&page_size=25&sort=trending");
    }

    void reloadTones()
    {
        const int m = mode.getSelectedId();
        if (m == 6) { loadLocalTones(); return; }
        if (! loggedIn()) { setStatus ("Zum Durchsuchen bitte anmelden."); return; }
        const char* paths[] = { "", "/tones/trending", "/tones/latest", "/tones/favorited?page_size=100", "/tones/created?page_size=100", "/tones/downloaded?page_size=100" };
        fetchTones (paths[juce::jlimit (1, 5, m)]);
    }

    void fetchTones (const juce::String& path)
    {
        setStatus ("Lade …");
        const int ticket = ++reqTicket;
        auto a = alive;
        juce::Thread::launch ([this, a, path, ticket]
        {
            const auto r = apiGet (path);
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
            onMain ([this, rows, st, ticket]
            {
                if (ticket != reqTicket.load()) return;
                allTones = rows;
                applyFilter();
                if (st == 401 || st == 403) setStatus ("Keine Berechtigung – bitte neu anmelden.");
                else if (st != 200) setStatus ("Keine Verbindung oder Fehler (" + juce::String (st) + ").");
            });
        });
    }

    void loadLocalTones()
    {
        allTones.clear(); tones.clear(); models.clear();
        for (bool ir : { false, true })
            for (auto& d : baseFolder (proc, ir).findChildFiles (juce::File::findDirectories, false))
            {
                ToneRow t; t.id = d.getFullPathName(); t.title = d.getFileName(); t.gear = ir ? "IR" : "NAM"; t.localDir = d;
                allTones.push_back (t);
            }
        applyFilter();
        setStatus (juce::String ((int) tones.size()) + " gespeicherte Töne (offline)");
    }

    void selectTone (int toneRow)
    {
        models.clear();
        modelList.updateContent();
        if (! juce::isPositiveAndBelow (toneRow, (int) tones.size())) { updateInfo(); return; }
        const auto t = tones[(size_t) toneRow];
        if (t.localDir != juce::File())
        {
            for (auto& f : t.localDir.findChildFiles (juce::File::findFiles, false))
            {
                if (f.getFileName().startsWith (".")) continue;
                ModelRow m; m.name = f.getFileNameWithoutExtension(); m.file = f; m.saved = true;
                models.push_back (m);
            }
            modelList.updateContent(); updateInfo();
            return;
        }
        setStatus ("Lade Modelle …");
        const int ticket = ++modelTicket;
        auto a = alive;
        const bool irTone = t.gear.containsIgnoreCase ("ir") && ! t.gear.containsIgnoreCase ("pedal");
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
            onMain ([this, rows, st, ticket, t, irTone]() mutable
            {
                if (ticket != modelTicket.load()) return;
                for (auto& m : rows)
                {
                    const auto ext = extOfUrl (m.url);
                    m.file = baseFolder (proc, isIrFile (juce::File ("x" + ext)) || irTone).getChildFile (cleanName (t.title)).getChildFile (cleanName (m.name) + ext);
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
            s << t.title << "\n" << t.gear << (t.format.isNotEmpty() ? "  ·  " + t.format : juce::String())
              << (t.creator.isNotEmpty() ? "  ·  von " + t.creator : juce::String());
        }
        info.setText (s, juce::dontSendNotification);
        repaint (picArea);
        const bool offline = mode.getSelectedId() == 6;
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
        if (m.url.isEmpty()) { setStatus ("Für dieses Modell gibt es keine Download-Adresse."); return; }
        setStatus ("Lade herunter: " + m.name + " …");
        auto a = alive;
        juce::Thread::launch ([this, a, m, done, mr]
        {
            if (getP ("t3k_access").isEmpty() || juce::Time::currentTimeMillis() > getP ("t3k_expires").getLargeIntValue()) refreshTokens();
            juce::MemoryBlock data;
            int status = 0;
            for (int attempt = 0; attempt < 2 && data.isEmpty(); ++attempt)
            {
                juce::URL u (m.url);
                auto opt = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                               .withConnectionTimeoutMs (20000)
                               .withExtraHeaders ("Authorization: Bearer " + getP ("t3k_access") + "\r\n")
                               .withStatusCode (&status).withNumRedirectsToFollow (5);
                if (auto in = u.createInputStream (opt))
                    if (status == 200) in->readIntoMemoryBlock (data);
                if (status == 401 && attempt == 0) refreshTokens(); else if (status != 200) break;
            }
            bool ok = false;
            if (data.getSize() > 16 && m.file.getParentDirectory().createDirectory().wasOk())
                ok = m.file.replaceWithData (data.getData(), data.getSize());
            if (! a->load()) return;
            onMain ([this, ok, status, m, done, mr]
            {
                if (! ok) { setStatus ("Download fehlgeschlagen (Antwort " + juce::String (status) + ")."); return; }
                if (juce::isPositiveAndBelow (mr, (int) models.size()) && models[(size_t) mr].id == m.id) models[(size_t) mr].saved = true;
                modelList.repaint(); updateInfo();
                setStatus ("Gespeichert: " + m.file.getFileName());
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
            menu.addSectionHeader ("Laden in …");
            for (int l = 0; l < 3; ++l) menu.addItem (100 + l, juce::String::fromUTF8 ("Split-Rack: NAM ") + juce::String (l + 1));
            menu.addItem (200, juce::String::fromUTF8 ("Block-Editor: gewählter Block (Nr. ") + juce::String (currentSlot() + 1) + ")");
        }
        else
        {
            for (int l = 0; l < 3; ++l)
            {
                juce::PopupMenu sub;
                for (int b = 0; b < 4; ++b) sub.addItem (300 + l * 10 + b, "Box " + juce::String (b + 1));
                menu.addSubMenu (juce::String::fromUTF8 ("Split-Rack: NAM ") + juce::String (l + 1) + " – IR", sub);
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
                                          .withTitle ("Löschen").withMessage (juce::String::fromUTF8 ("Datei „") + f.getFileName() + juce::String::fromUTF8 ("“ von der Platte löschen?"))
                                          .withButton ("Löschen").withButton ("Abbrechen").withAssociatedComponent (this),
                                      [this, safe = juce::Component::SafePointer<Panel> (this), f] (int res)
        {
            if (safe == nullptr || res != 1) return;
            const bool ok = f.moveToTrash() || f.deleteFile();
            afterDelete (ok, f);
        });
    }

    void afterDelete (bool ok, const juce::File& f)
    {
        if (! ok) { setStatus ("Konnte nicht löschen: " + f.getFileName()); return; }
        if (mode.getSelectedId() == 6) selectTone (toneList.getSelectedRow());
        else for (auto& m : models) if (m.file == f) m.saved = false;
        modelList.repaint(); updateInfo();
        setStatus ("Gelöscht: " + f.getFileName());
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
            const auto d = baseFolder (proc, ir).getChildFile (cleanName (t.title));
            if (d.isDirectory()) dirs.push_back (d);
        }
        if (dirs.empty()) { setStatus ("Von diesem Ton ist nichts gespeichert."); return; }
        juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon)
                                          .withTitle ("Löschen").withMessage (juce::String::fromUTF8 ("Alle gespeicherten Modelle von „") + t.title + juce::String::fromUTF8 ("“ löschen?"))
                                          .withButton ("Alle löschen").withButton ("Abbrechen").withAssociatedComponent (this),
                                      [this, safe = juce::Component::SafePointer<Panel> (this), dirs] (int res)
        {
            if (safe == nullptr || res != 1) return;
            bool ok = true;
            for (auto& d : dirs) ok = (d.moveToTrash() || d.deleteRecursively()) && ok;
            if (mode.getSelectedId() == 6) loadLocalTones(); else { for (auto& m : models) m.saved = false; modelList.repaint(); updateInfo(); }
            setStatus (ok ? "Ton gelöscht." : "Nicht alles konnte gelöscht werden.");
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
        drawThumb (g, t.imageUrl, juce::Rectangle<int> (6, 4, 46, 46));
        g.setColour (Theme::text);
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText (t.title, 58, 6, w - 134, 20, juce::Justification::centredLeft, true);
        g.setColour (Theme::textDim);
        g.setFont (11.5f);
        g.drawText (t.gear + (t.creator.isNotEmpty() ? "  ·  " + t.creator : juce::String()), 58, 28, w - 134, 16, juce::Justification::centredLeft, true);
        if (t.downloads > 0)
        {
            g.setColour (Theme::textFaint);
            g.drawText (juce::String (t.downloads) + " ↓", w - 74, 6, 66, 20, juce::Justification::centredRight);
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
            g.setFont (13.0f);
            g.drawText (m.name, 8, 0, w - 110, h, juce::Justification::centredLeft, true);
            g.setColour (m.saved ? Theme::good : Theme::textFaint);
            g.drawText (m.saved ? juce::String::fromUTF8 ("✓ gespeichert") : juce::String::fromUTF8 ("nur online"), w - 104, 0, 98, h, juce::Justification::centredRight);
        }
        void selectedRowsChanged (int) override { if (owner) owner->updateInfo(); }
        void listBoxItemDoubleClicked (int, const juce::MouseEvent&) override { if (owner) owner->loadMenu(); }
    };

    void timerCallback() override {}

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
    juce::ComboBox mode;
    juce::ListBox toneList, modelList;
    ModelModel modelModel;
    std::map<juce::String, juce::Image> imgs;
    std::set<juce::String> pending;
    std::vector<ToneRow> allTones, tones;
    std::vector<ModelRow> models;
    juce::ComboBox kind;
    juce::String loginCode;
    juce::Rectangle<int> toneArea, modelArea, codeArea, picArea;
};

class Win : public juce::DocumentWindow
{
public:
    Win (TitanProcessor& p, std::function<int()> s, std::function<void()> l)
        : juce::DocumentWindow ("NAM Player – TONE3000 (Amps, Effekte, IRs laden)", juce::Colour (0xff1b1d22), juce::DocumentWindow::closeButton)
    {
        setContentOwned (new Panel (p, std::move (s), std::move (l)), true);
        setUsingNativeTitleBar (true);
        setResizable (true, false);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
        toFront (true);
    }
    void closeButtonPressed() override { delete this; }
};

juce::Component::SafePointer<Win> instanceWin;
} // namespace

void show (TitanProcessor& p, std::function<int()> currentSlot, std::function<void()> onLoaded)
{
    if (instanceWin != nullptr) { instanceWin->toFront (true); return; }
    instanceWin = new Win (p, std::move (currentSlot), std::move (onLoaded));
}
} // namespace dtm::Tone3000
