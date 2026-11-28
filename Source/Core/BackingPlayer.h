#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_devices/juce_audio_devices.h>

namespace dtm
{
// Spielt eine Audiodatei (MP3/WAV/FLAC/OGG/AIFF, Mac zusaetzlich M4A) zum Mitspielen ab.
// Wird nach dem Amp in den Ausgang gemischt -> laeuft ueber dasselbe Interface, latenzfrei synchron.
class BackingPlayer
{
public:
    BackingPlayer()
    {
        formats.registerBasicFormats();
        readThread.startThread();
    }
    ~BackingPlayer()
    {
        transport.setSource (nullptr);
        reader.reset();
        readThread.stopThread (2000);
    }

    // Message-Thread
    bool load (const juce::File& f, juce::String& error)
    {
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
        if (r == nullptr) { error = "Format nicht lesbar"; return false; }
        const double fileRate = r->sampleRate;
        auto src = std::make_unique<juce::AudioFormatReaderSource> (r.release(), true);
        src->setLooping (looping.load());
        transport.stop();
        transport.setSource (src.get(), 1 << 16, &readThread, fileRate, 2);
        reader = std::move (src);
        file = f;
        return true;
    }
    void play() { if (reader) transport.start(); }
    void pause() { transport.stop(); }
    void stop() { transport.stop(); transport.setPosition (0.0); }
    void togglePlay() { if (transport.isPlaying()) pause(); else play(); }
    bool isPlaying() const { return transport.isPlaying(); }
    bool hasFile() const { return reader != nullptr; }
    juce::File getFile() const { return file; }
    void setLooping (bool l) { looping.store (l); if (reader) reader->setLooping (l); }
    bool isLooping() const { return looping.load(); }
    double getPosition() const { return transport.getCurrentPosition(); }
    double getLength() const { return transport.getLengthInSeconds(); }
    void setPosition (double s) { transport.setPosition (s); }
    void setGainDb (float db) { gain.store (juce::Decibels::decibelsToGain (db, -60.0f)); }

    // Audio-Zustand
    void prepare (double sampleRate, int maxBlock)
    {
        transport.prepareToPlay (maxBlock, sampleRate);
        buffer.setSize (2, maxBlock);
    }
    // Liefert n Samples (Stereo) in L/R; false = nichts zu spielen
    bool render (float* L, float* R, int n) noexcept
    {
        if (reader == nullptr || ! transport.isPlaying() || n > buffer.getNumSamples()) return false;
        juce::AudioSourceChannelInfo info (&buffer, 0, n);
        transport.getNextAudioBlock (info);
        const float g = gain.load();
        for (int i = 0; i < n; ++i)
        {
            L[i] = buffer.getSample (0, i) * g;
            R[i] = buffer.getSample (1, i) * g;
        }
        return true;
    }

private:
    juce::AudioFormatManager formats;
    juce::TimeSliceThread readThread { "DTM Backing" };
    juce::AudioTransportSource transport;
    std::unique_ptr<juce::AudioFormatReaderSource> reader;
    juce::AudioBuffer<float> buffer;
    std::atomic<float> gain { 0.7f };
    std::atomic<bool> looping { true };
    juce::File file;
};
} // namespace dtm
