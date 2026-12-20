#include "NamBlock.h"
#include <filesystem>
#include "NAM/dsp.h"
#include "NAM/get_dsp.h"
#include "json.hpp"
#include "NAM/container.h"
#include "NAM/sequential.h"
#include "NAM/linear.h"
#include "NAM/lstm.h"
#include "NAM/convnet.h"
#include "NAM/wavenet/model.h"
namespace iplug { constexpr double PI = 3.14159265358979323846; }
#ifndef DEFAULT_BLOCK_SIZE
 #define DEFAULT_BLOCK_SIZE 512
#endif
#include "dsp/ResamplingContainer/ResamplingContainer.h"

namespace dtm
{
enum NamP { pIn, pOut, pBass, pMid, pTreble, pNormalize, pModelLevel };

static std::atomic<float> gRefDbu { 12.0f };
static std::atomic<float> gOutDbu { 16.0f };
static std::atomic<int> gRefVersion { 0 };
static std::atomic<int> gAutoLevel { 0 };   // 0 = nur wo "Pegel aus Modell" an ist, 1 = bei allen Modellen mit Pegelangabe, 2 = bei allen (ohne Angabe: +12 dBu)

static juce::File settingsFile()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player").getChildFile ("einstellungen.xml");
}

float NamBlock::getInterfaceRefDbu() { return gRefDbu.load(); }

static void saveGlobalSettings();

void NamBlock::setInterfaceRefDbu (float dbu)
{
    gRefDbu.store (juce::jlimit (-10.0f, 30.0f, dbu));
    ++gRefVersion;
    saveGlobalSettings();
}

int NamBlock::getAutoLevelMode() { return gAutoLevel.load(); }

void NamBlock::setAutoLevelMode (int m)
{
    gAutoLevel.store (juce::jlimit (0, 2, m));
    ++gRefVersion;
    saveGlobalSettings();
}

float NamBlock::getInterfaceOutDbu() { return gOutDbu.load(); }

void NamBlock::setInterfaceOutDbu (float dbu)
{
    gOutDbu.store (juce::jlimit (-10.0f, 30.0f, dbu));
    saveGlobalSettings();
}

static void saveGlobalSettings()
{
    auto f = settingsFile();
    f.getParentDirectory().createDirectory();
    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (f));
    if (xml == nullptr || ! xml->hasTagName ("DTMEinstellungen")) xml = std::make_unique<juce::XmlElement> ("DTMEinstellungen");
    xml->setAttribute ("interfaceRefDbu", (double) gRefDbu.load());
    xml->setAttribute ("interfaceOutDbu", (double) gOutDbu.load());
    xml->setAttribute ("autoPegel", gAutoLevel.load());
    xml->writeTo (f);
}

void NamBlock::loadGlobalSettings()
{
    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (settingsFile()));
    if (xml != nullptr && xml->hasTagName ("DTMEinstellungen"))
    {
        gRefDbu.store ((float) xml->getDoubleAttribute ("interfaceRefDbu", 12.0));
        gOutDbu.store ((float) xml->getDoubleAttribute ("interfaceOutDbu", 16.0));
        gAutoLevel.store (xml->getIntAttribute ("autoPegel", 0));
        ++gRefVersion;
    }
}

NamBlock::NamBlock (BlockType t) : MonoBlock (t) {}
NamBlock::~NamBlock() = default;

// Die Architekturen registrieren sich ueber statische Objekte in ihren .cpp-Dateien. Liegen diese in einer statischen
// Bibliothek, wirft der Linker sie weg (z. B. "No config parser registered for architecture: SlimmableContainer").
// Ein echter Verweis auf jede create_config-Funktion haelt sie im Programm.
using CfgFn = std::unique_ptr<nam::ModelConfig> (*) (const nlohmann::json&, double);
static CfgFn* keepArchitectures()
{
    static CfgFn fns[] = { &nam::container::create_config, &nam::sequential::create_config, &nam::linear::create_config,
                           &nam::lstm::create_config, &nam::convnet::create_config, &nam::wavenet::create_config };
    return fns;
}

static CfgFn* volatile keepSink = nullptr;

static void logLoad (const juce::File& f, const juce::String& msg)
{
    auto log = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NAM Player").getChildFile ("nam-log.txt");
    log.getParentDirectory().createDirectory();
    log.appendText (juce::Time::getCurrentTime().toString (true, true) + "  " + f.getFullPathName() + "\n    " + msg + "\n");
}

bool NamBlock::loadModel (const juce::File& f, juce::String& err)
{
    keepSink = keepArchitectures(); // volatile Zuweisung: haelt die Verweise auch bei LTO
    try
    {
        nam::DspLoadOptions opts;
        opts.prewarm = false; // erst in prepare()
        if (! f.existsAsFile()) { err = "Datei nicht gefunden: " + f.getFullPathName(); error = err; return false; }
        std::unique_ptr<nam::DSP> m;
        juce::StringPairArray meta;
        if (f.hasFileExtension ("wav"))
        {
           #if JUCE_WINDOWS
            const std::filesystem::path path (f.getFullPathName().toWideCharPointer());
           #else
            const std::filesystem::path path (f.getFullPathName().toStdString());
           #endif
            m = nam::get_dsp (path, opts);
        }
        else
        {
            // .nam ueber JUCE einlesen und als JSON uebergeben: unabhaengig von Pfad-Kodierung (Umlaute, Leerzeichen, Netzlaufwerk)
            juce::MemoryBlock mb;
            if (! f.loadFileAsData (mb) || mb.getSize() == 0) { err = "Datei konnte nicht gelesen werden: " + f.getFileName(); error = err; return false; }
            const char* b = static_cast<const char*> (mb.getData());
            size_t len = mb.getSize();
            if (len >= 3 && (unsigned char) b[0] == 0xEF && (unsigned char) b[1] == 0xBB && (unsigned char) b[2] == 0xBF) { b += 3; len -= 3; } // UTF-8-BOM
            const auto j = nlohmann::json::parse (b, b + len);
            m = nam::get_dsp (j, opts);
            meta = juce::StringPairArray();
            if (j.contains ("metadata") && j["metadata"].is_object())
            {
                for (auto it = j["metadata"].begin(); it != j["metadata"].end(); ++it)
                {
                    if (it.value().is_string()) meta.set (it.key(), juce::String::fromUTF8 (it.value().get<std::string>().c_str()));
                    else if (it.value().is_number()) meta.set (it.key(), juce::String (it.value().get<double>(), 1));
                }
            }
        }
        if (! m) { err = "Modell konnte nicht geladen werden"; error = err; logLoad (f, err); return false; }
        model = std::move (m);
        modelFile = f;
        modelRate = model->GetExpectedSampleRate() > 0 ? model->GetExpectedSampleRate() : 48000.0;
        hasLoudness = model->HasLoudness();
        loudnessComp = 1.0f;
        if (hasLoudness)
        {
            const double l = model->GetLoudness();
            loudnessComp = (float) std::pow (10.0, (-18.0 - l) / 20.0);
        }
        // Infos aus der Datei: Name, Geraet, Typ, Ersteller, Aufnahmepegel
        const juce::String gearType = meta["gear_type"].toLowerCase();
        const bool isWav = f.hasFileExtension ("wav");
        fullRig = gearType.contains ("cab") || (getType() == BlockType::NamCab && (isWav || gearType.isEmpty()));
        hasInLevel = meta.containsKey ("input_level_dbu");
        inLevelDbu = hasInLevel ? meta["input_level_dbu"].getFloatValue() : 0.0f;
        juce::String name = meta["name"].isNotEmpty() ? meta["name"] : f.getFileNameWithoutExtension();
        modelInfo = name;
        const juce::String mk = meta["gear_make"].trim(), md = meta["gear_model"].trim();
        const juce::String gear = md.startsWithIgnoreCase (mk) ? md : mk.startsWithIgnoreCase (md) ? mk : (mk + " " + md).trim();
        if (gear.isNotEmpty()) modelInfo << "  |  " << gear;
        if (gearType.isNotEmpty())
        {
            const juce::String typ = gearType.contains ("cab") ? "Full Rig" : gearType == "pedal" ? "Pedal" : gearType == "preamp" ? "Vorstufe"
                                   : gearType.contains ("amp") ? "Amp" : gearType;
            modelInfo << "  |  " << typ;
        }
        if (meta["modeled_by"].isNotEmpty()) modelInfo << "  |  von " << meta["modeled_by"];
        modelInfo << "  |  " << juce::String (modelRate / 1000.0, 1) << " kHz";
        if (hasInLevel) modelInfo << "  |  aufgenommen mit " << juce::String (inLevelDbu, 1) << " dBu";
        if (model->NumOutputChannels() > 1) modelInfo << "  |  Stereo-IR";
        note.clear();
        seenRefVersion = -1;
        error.clear();
        if (maxBlockSize > 0 && sr > 0) prepareModel();
        return true;
    }
    catch (const std::exception& e)
    {
        err = juce::String ("NAM-Fehler: ") + e.what();
        error = err;
        model.reset();
        logLoad (f, err);
        return false;
    }
    catch (...)
    {
        err = "NAM-Fehler: unbekannter Fehler beim Laden";
        error = err;
        model.reset();
        logLoad (f, err);
        return false;
    }
}

void NamBlock::prepareModel()
{
    if (! model) return;
    resampler.reset();
    const bool needResample = std::abs (modelRate - sr) > 1.0 && ! model->SupportsArbitrarySampleRate();
    if (needResample)
    {
        maxEncapsulated = (int) std::ceil (maxBlockSize * modelRate / sr) * 2 + 64;
        try { model->Reset (modelRate, maxEncapsulated); } catch (...) {}
        resampler = std::make_unique<::dsp::ResamplingContainer<float, 1, 12>> (modelRate);
        resampler->Reset (sr, maxBlockSize);
    }
    else
    {
        maxEncapsulated = maxBlockSize;
        try { model->Reset (sr, maxBlockSize); } catch (...) {}
    }
    try { model->prewarm(); } catch (...) {}
    tmpOut2.assign ((size_t) maxEncapsulated * 2, 0.0f);
}

void NamBlock::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    maxBlockSize = maxBlock;
    inBuf.assign ((size_t) maxBlock, 0.0f);
    outBuf.assign ((size_t) maxBlock, 0.0f);
    inGain.prepare (sr, 20.0f, 1.0f);
    outGain.prepare (sr, 20.0f, 1.0f);
    prepareModel();
    firstUpdate = true;
}

void NamBlock::reset() {}

int NamBlock::getLatency() const { return resampler ? resampler->GetLatency() : 0; }

void NamBlock::paramsChanged()
{
    // Pegel aus Modell: Bezugspegel des Interfaces minus Aufnahmepegel des Modells, damit es so stark zerrt wie der echte Amp
    const int am = gAutoLevel.load();
    const bool want = param (pModelLevel) > 0.5f || am >= 1;
    const bool have = hasInLevel || am == 2;
    const float modelDbu = hasInLevel ? inLevelDbu : 12.0f;   // ohne Angabe im Modell: Standard +12 dBu
    const float levelDb = (want && have) ? gRefDbu.load() - modelDbu : 0.0f;
    inGain.set (dbToGain (param (pIn) + levelDb));
    const float norm = param (pNormalize) > 0.5f ? loudnessComp : 1.0f;
    outGain.set (dbToGain (param (pOut)) * norm);
    bass.lowShelf (120.0, 0.7, param (pBass), sr);
    mid.peak (700.0, 0.8, param (pMid), sr);
    treble.highShelf (3000.0, 0.7, param (pTreble), sr);
    eqActive = std::abs (param (pBass)) > 0.01f || std::abs (param (pMid)) > 0.01f || std::abs (param (pTreble)) > 0.01f;
}

void NamBlock::processMono (float* x, int n) noexcept
{
    if (! model)
        return; // ohne Modell: durchreichen
    if (const int v = gRefVersion.load(); v != seenRefVersion) { seenRefVersion = v; paramsChanged(); }
    for (int i = 0; i < n; ++i) inBuf[(size_t) i] = x[i] * inGain.next();
    float* in[] = { inBuf.data() };
    float* out[] = { outBuf.data() };
    const bool multiOut = model->NumOutputChannels() > 1;
    try
    {
        if (resampler)
        {
            resampler->ProcessBlock (in, out, n, [this, multiOut] (float** i, float** o, int m)
            {
                if (multiOut)
                {
                    float* o2[] = { o[0], tmpOut2.data() + maxEncapsulated };
                    model->process (i, o2, m);
                }
                else model->process (i, o, m);
            });
        }
        else if (multiOut)
        {
            float* o2[] = { outBuf.data(), tmpOut2.data() };
            model->process (in, o2, n);
        }
        else model->process (in, out, n);
    }
    catch (...) { std::fill (outBuf.begin(), outBuf.begin() + n, 0.0f); }

    for (int i = 0; i < n; ++i)
    {
        float v = outBuf[(size_t) i];
        if (! std::isfinite (v)) v = 0.0f;
        if (eqActive) v = treble.process (mid.process (bass.process (v)));
        x[i] = v * outGain.next();
    }
}

void NamBlock::saveExtra (juce::ValueTree& t) const
{
    if (modelFile != juce::File()) t.setProperty ("namFile", modelFile.getFullPathName(), nullptr);
}

void NamBlock::loadExtra (const juce::ValueTree& t)
{
    const auto path = t.getProperty ("namFile").toString();
    if (path.isEmpty()) return;
    juce::File f (path);
    juce::String err;
    if (f.existsAsFile()) loadModel (f, err);
    else { modelFile = f; error = "Datei fehlt: " + f.getFileName(); }
}

juce::String NamBlock::getStatusText() const
{
    if (error.isNotEmpty()) return error;
    if (! model) return "Kein Modell geladen";
    return note.isNotEmpty() ? modelInfo + "  |  " + note : modelInfo;
}
} // namespace dtm
