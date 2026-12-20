#pragma once
#include "NamBlock.h"

namespace dtm
{
// Regler-Set (.dtmset): mehrere NAM-Modelle desselben Geraets (z. B. Gain 2, 4, 6, 8) in EINER Datei.
// Ein Regler (0..10) blendet zwischen den zwei benachbarten Modellen. Gerechnet werden nur diese zwei.
namespace NamSetFile
{
struct Item { float pos = 0.0f; juce::String name; juce::MemoryBlock data; };

inline juce::File setsFolder()
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player").getChildFile ("Sets");
    f.createDirectory();
    return f;
}

inline juce::String safeName (juce::String s)
{
    s = s.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ._-").trim();
    return s.isEmpty() ? juce::String ("Modell") : s;
}

inline bool write (const juce::File& out, const juce::String& name, const std::vector<Item>& items, juce::String& error)
{
    juce::ValueTree t ("DTMSet");
    t.setProperty ("name", name, nullptr);
    for (auto& it : items)
    {
        juce::ValueTree m ("Modell");
        m.setProperty ("pos", it.pos, nullptr);
        m.setProperty ("name", it.name, nullptr);
        m.setProperty ("data", juce::var (it.data), nullptr);
        t.appendChild (m, nullptr);
    }
    out.deleteFile();
    juce::FileOutputStream os (out);
    if (! os.openedOk()) { error = juce::String::fromUTF8 ("Datei kann nicht geschrieben werden"); return false; }
    os.writeText ("DTMSET1", false, false, nullptr);
    t.writeToStream (os);
    os.flush();
    return true;
}

// Packt die Modelle nach Dokumente/NAM Player/Sets/<Name>/ aus. Ergebnis: (Position, Datei), nach Position sortiert.
inline bool extract (const juce::File& in, juce::String& setName, std::vector<std::pair<float, juce::File>>& out, juce::String& error)
{
    juce::FileInputStream is (in);
    if (! is.openedOk()) { error = juce::String::fromUTF8 ("Set-Datei nicht lesbar"); return false; }
    char head[7] = {};
    if (is.read (head, 7) != 7 || juce::String (head, 7) != "DTMSET1") { error = juce::String::fromUTF8 ("Das ist kein Regler-Set (.dtmset)"); return false; }
    auto t = juce::ValueTree::readFromStream (is);
    if (! t.isValid() || ! t.hasType ("DTMSet") || t.getNumChildren() == 0) { error = juce::String::fromUTF8 ("Regler-Set ist leer oder beschädigt"); return false; }
    setName = t.getProperty ("name").toString();
    auto dir = setsFolder().getChildFile (safeName (in.getFileNameWithoutExtension()));
    dir.createDirectory();
    int k = 0;
    for (auto m : t)
    {
        auto* mb = m.getProperty ("data").getBinaryData();
        if (mb == nullptr) continue;
        auto f = dir.getChildFile (juce::String (k++).paddedLeft ('0', 2) + "_" + safeName (m.getProperty ("name").toString()));
        if (! f.existsAsFile() || f.getSize() != (juce::int64) mb->getSize()) f.replaceWithData (mb->getData(), mb->getSize());
        out.push_back ({ (float) (double) m.getProperty ("pos"), f });
    }
    std::sort (out.begin(), out.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
    return ! out.empty();
}
} // namespace NamSetFile

class NamSetBlock : public MonoBlock
{
public:
    NamSetBlock() : MonoBlock (BlockType::NamSet) {}

    void prepare (double sr, int maxBlock) override
    {
        rate = sr; maxB = maxBlock;
        bufA.assign ((size_t) maxBlock, 0.0f);
        bufB.assign ((size_t) maxBlock, 0.0f);
        wbuf.assign ((size_t) maxBlock, 0.0f);
        posS.prepare (sr, 40.0f, param (kPosIdx));
        for (auto& m : members) m.blk->forcePrepare (sr, maxBlock);
    }
    void reset() override { for (auto& m : members) m.blk->reset(); }
    int getLatency() const override { return members.empty() ? 0 : members.front().blk->getLatency(); }
    bool isResourceLoaded() const override { return ! members.empty(); }

    bool loadSet (const juce::File& f, juce::String& error)
    {
        std::vector<std::pair<float, juce::File>> files;
        juce::String nm;
        if (! NamSetFile::extract (f, nm, files, error)) return false;
        std::vector<Member> list;
        for (auto& pf : files)
        {
            Member m;
            m.pos = pf.first;
            m.blk = std::make_unique<NamBlock> (BlockType::NamAmp);
            if (rate > 0) m.blk->forcePrepare (rate, maxB);
            juce::String e;
            if (! m.blk->loadModel (pf.second, e)) { error = pf.second.getFileName() + ": " + e; return false; }
            list.push_back (std::move (m));
        }
        members = std::move (list);   // Aufruf nur auf einem noch nicht eingehaengten Block
        setFile = f;
        setName = nm.isNotEmpty() ? nm : f.getFileNameWithoutExtension();
        firstSeen = true;
        return true;
    }

    void saveExtra (juce::ValueTree& t) const override
    {
        if (setFile != juce::File()) t.setProperty ("setFile", setFile.getFullPathName(), nullptr);
    }
    void loadExtra (const juce::ValueTree& t) override
    {
        const auto p = t.getProperty ("setFile").toString();
        if (p.isEmpty()) return;
        juce::File f (p);
        juce::String err;
        if (f.existsAsFile()) loadSet (f, err);
        else { setFile = f; statusErr = "Datei fehlt: " + f.getFileName(); }
    }
    juce::String getStatusText() const override
    {
        if (statusErr.isNotEmpty()) return statusErr;
        if (members.empty()) return juce::String::fromUTF8 ("Kein Regler-Set geladen");
        return juce::String::fromUTF8 ("Regler-Set: ") + setName + " (" + juce::String ((int) members.size()) + juce::String::fromUTF8 (" Stufen)");
    }

    void processMono (float* x, int n) noexcept override
    {
        if (members.empty()) return;
        const int cnt = (int) members.size();
        posS.set (param (kPosIdx));
        if (firstSeen) { posS.snap (param (kPosIdx)); firstSeen = false; }
        const float p0 = posS.current;
        int lo = 0;
        while (lo + 1 < cnt - 1 && p0 >= members[(size_t) lo + 1].pos) ++lo;    // Paar (lo, lo+1)
        if (cnt == 1) { members[0].blk->processMono (x, n); return; }
        const float a = members[(size_t) lo].pos, b = members[(size_t) lo + 1].pos;
        const float span = std::max (1.0e-4f, b - a);
        float wMin = 1.0f, wMax = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float w = juce::jlimit (0.0f, 1.0f, (posS.next() - a) / span);
            wbuf[(size_t) i] = w;
            wMin = std::min (wMin, w); wMax = std::max (wMax, w);
        }
        auto* A = members[(size_t) lo].blk.get();
        auto* B = members[(size_t) lo + 1].blk.get();
        const bool needA = wMin < 0.999f, needB = wMax > 0.001f;
        if (needA && needB)
        {
            std::copy (x, x + n, bufA.begin());
            std::copy (x, x + n, bufB.begin());
            A->processMono (bufA.data(), n);
            B->processMono (bufB.data(), n);
            for (int i = 0; i < n; ++i) x[i] = bufA[(size_t) i] + wbuf[(size_t) i] * (bufB[(size_t) i] - bufA[(size_t) i]);
        }
        else if (needB) B->processMono (x, n);
        else A->processMono (x, n);
    }

    static constexpr int kPosIdx = 7;   // Regler "pos" (nach den 7 NAM-Parametern)

protected:
    void perBlockUpdate() override
    {
        // dieselben Werte (Eingang, Ausgang, EQ, Schalter) an alle Modelle weiterreichen
        std::array<float, kParamsPerSlot> norm {};
        const auto& mi = members.empty() ? info : members.front().blk->getInfo();
        for (size_t i = 0; i < mi.params.size() && i < info.params.size(); ++i) norm[i] = mi.params[i].toNorm (real[i]);
        for (auto& m : members) m.blk->update (norm.data(), context);
    }

private:
    struct Member { float pos = 0.0f; std::unique_ptr<NamBlock> blk; };
    std::vector<Member> members;
    std::vector<float> bufA, bufB, wbuf;
    Smoother posS;
    double rate = 0.0;
    int maxB = 0;
    bool firstSeen = true;
    juce::File setFile;
    juce::String setName, statusErr;
};
} // namespace dtm
