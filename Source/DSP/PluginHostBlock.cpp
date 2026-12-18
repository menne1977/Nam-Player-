#include "PluginHostBlock.h"
#include "../UI/Tips.h"

namespace dtm
{
namespace
{
class HostedPluginWindow : public juce::DocumentWindow
{
public:
    HostedPluginWindow (const juce::String& name, juce::AudioProcessorEditor* editor)
        : DocumentWindow (name, juce::Colour (0xff1b1e23), DocumentWindow::closeButton | DocumentWindow::minimiseButton)
    {
        setUsingNativeTitleBar (true);
        // Manche Plugins melden 0 x 0, solange das Fenster noch nicht offen ist
        if (editor->getWidth() < 50 || editor->getHeight() < 50) editor->setSize (juce::jmax (420, editor->getWidth()), juce::jmax (260, editor->getHeight()));
        setContentOwned (editor, true);
        setResizable (editor->isResizable(), false);
        // in die Mitte des Bildschirms, auf dem das Programm laeuft, und sichtbar halten
        const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
        if (d != nullptr)
        {
            const auto area = d->userArea;
            setBounds (juce::Rectangle<int> (getWidth(), getHeight()).withCentre (area.getCentre()).constrainedWithin (area));
        }
        else centreWithSize (getWidth(), getHeight());
        setAlwaysOnTop (false);
        setVisible (true);
        toFront (true);
    }
    void closeButtonPressed() override { setVisible (false); }
    dtm::Tips::RaiseOnClick raise { *this };
};
} // namespace

enum PlugP { pIn, pOut, pMix };

PluginHostBlock::PluginHostBlock (juce::AudioPluginFormatManager* fm) : Block (BlockType::Plugin), formatManager (fm) {}

PluginHostBlock::~PluginHostBlock()
{
    closeEditor();
    if (instance) instance->releaseResources();
    instance.reset();
}

void PluginHostBlock::closeEditor()
{
    window.reset();
}

bool PluginHostBlock::loadFromDescription (const juce::PluginDescription& d, juce::String& err)
{
    if (formatManager == nullptr) { err = "Kein Plugin-Formatmanager"; return false; }
    auto inst = formatManager->createPluginInstance (d, sr > 0 ? sr : 48000.0, maxBlockSize > 0 ? maxBlockSize : 512, err);
    if (inst == nullptr) { error = err; return false; }

    // Stereo bevorzugen, sonst Mono
    juce::AudioProcessor::BusesLayout stereo;
    stereo.inputBuses.add (juce::AudioChannelSet::stereo());
    stereo.outputBuses.add (juce::AudioChannelSet::stereo());
    if (! inst->setBusesLayout (stereo))
    {
        juce::AudioProcessor::BusesLayout mono;
        mono.inputBuses.add (juce::AudioChannelSet::mono());
        mono.outputBuses.add (juce::AudioChannelSet::mono());
        inst->setBusesLayout (mono);
    }
    closeEditor();
    instance = std::move (inst);
    description = d;
    error.clear();
    if (prepared) prepare (sr, maxBlockSize);
    return true;
}

bool PluginHostBlock::loadPlugin (const juce::File& file, juce::String& err)
{
    if (formatManager == nullptr) { err = "Kein Plugin-Formatmanager"; return false; }
    juce::OwnedArray<juce::PluginDescription> found;
    for (auto* fmt : formatManager->getFormats())
    {
        if (fmt->fileMightContainThisPluginType (file.getFullPathName()))
            fmt->findAllTypesForFile (found, file.getFullPathName());
        if (! found.isEmpty()) break;
    }
    if (found.isEmpty()) { err = "Kein Plugin in der Datei gefunden"; error = err; return false; }
    // Effekte bevorzugen
    const juce::PluginDescription* pick = found.getFirst();
    for (auto* d : found)
        if (! d->isInstrument) { pick = d; break; }
    return loadFromDescription (*pick, err);
}

void PluginHostBlock::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate; maxBlockSize = maxBlock;
    buffer.setSize (2, maxBlock);
    dryL.assign ((size_t) maxBlock, 0.0f);
    dryR.assign ((size_t) maxBlock, 0.0f);
    midi.ensureSize (256);
    inG.prepare (sr, 20.0f, 1.0f);
    outG.prepare (sr, 20.0f, 1.0f);
    mix.prepare (sr, 20.0f, 1.0f);
    if (instance)
    {
        instance->setRateAndBufferSizeDetails (sr, maxBlock);
        instance->prepareToPlay (sr, maxBlock);
    }
    prepared = true;
    firstUpdate = true;
}

void PluginHostBlock::reset() { if (instance) instance->reset(); }

void PluginHostBlock::paramsChanged()
{
    inG.set (dbToGain (param (pIn)));
    outG.set (dbToGain (param (pOut)));
    mix.set (param (pMix) / 100.0f);
}

void PluginHostBlock::process (float* L, float* R, int n, bool& stereo) noexcept
{
    if (! instance) return;
    if (! stereo) std::copy (L, L + n, R);
    std::copy (L, L + n, dryL.begin());
    std::copy (R, R + n, dryR.begin());
    const int nch = std::max (instance->getTotalNumInputChannels(), instance->getTotalNumOutputChannels());
    const bool monoPlugin = nch <= 1;
    for (int i = 0; i < n; ++i)
    {
        const float g = inG.next();
        if (monoPlugin) buffer.setSample (0, i, 0.5f * (L[i] + R[i]) * g);
        else { buffer.setSample (0, i, L[i] * g); buffer.setSample (1, i, R[i] * g); }
    }
    juce::AudioBuffer<float> view (buffer.getArrayOfWritePointers(), juce::jmax (1, juce::jmin (2, nch)), n);
    midi.clear();
    if (instance->isSuspended())
        ; // nichts
    else
        instance->processBlock (view, midi);
    for (int i = 0; i < n; ++i)
    {
        const float m = mix.next(), og = outG.next();
        const float wl = buffer.getSample (0, i) * og;
        const float wr = (monoPlugin ? buffer.getSample (0, i) : buffer.getSample (1, i)) * og;
        L[i] = dryL[(size_t) i] * (1.0f - m) + wl * m;
        R[i] = dryR[(size_t) i] * (1.0f - m) + wr * m;
    }
    stereo = true;
}

void PluginHostBlock::showEditor()
{
    if (! instance) return;
    if (window) { window->setVisible (true); window->setMinimised (false); window->toFront (true); return; }
    juce::AudioProcessorEditor* ed = instance->hasEditor() ? instance->createEditorIfNeeded() : nullptr;
    if (ed == nullptr) ed = new juce::GenericAudioProcessorEditor (*instance);   // Plugin ohne eigene Oberflaeche: Regler-Liste
    window = std::make_unique<HostedPluginWindow> (instance->getName() + "  (NAM Player)", ed);
}

void PluginHostBlock::saveExtra (juce::ValueTree& t) const
{
    if (! instance) return;
    if (auto xml = description.createXml())
        t.setProperty ("pluginDesc", xml->toString (juce::XmlElement::TextFormat().singleLine()), nullptr);
    juce::MemoryBlock mb;
    instance->getStateInformation (mb);
    t.setProperty ("pluginState", mb.toBase64Encoding(), nullptr);
}

void PluginHostBlock::loadExtra (const juce::ValueTree& t)
{
    const auto descStr = t.getProperty ("pluginDesc").toString();
    if (descStr.isEmpty()) return;
    auto xml = juce::parseXML (descStr);
    juce::PluginDescription d;
    if (xml == nullptr || ! d.loadFromXml (*xml)) { error = "Plugin-Beschreibung ungueltig"; return; }
    juce::String err;
    if (! loadFromDescription (d, err)) { error = "Plugin fehlt: " + d.name; return; }
    juce::MemoryBlock mb;
    if (mb.fromBase64Encoding (t.getProperty ("pluginState").toString()) && mb.getSize() > 0)
        instance->setStateInformation (mb.getData(), (int) mb.getSize());
}

juce::String PluginHostBlock::getStatusText() const
{
    if (error.isNotEmpty()) return error;
    if (! instance) return "Kein Plugin geladen";
    return instance->getName() + "  |  " + description.pluginFormatName;
}
} // namespace dtm
