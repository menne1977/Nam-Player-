#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <vector>

namespace dtm
{
// Drei Aufnahme-Spuren (Gitarre 1, Gitarre 2, Bass) zum Einspielen mit Mitspielen und Analyse.
// Aufgenommen wird das Signal NACH der Effektkette (Mono). Beim Aufnehmen einer Spur gilt deren Eingangswahl
// (Links / Rechts / Summe), die anderen Spuren laufen mit (Overdub). Die Wiedergabe wird hinter der Kette in den
// Ausgang gemischt, wie beim Backing-Track.
class TrackRecorder
{
public:
    static constexpr int kTracks = 3;
    static constexpr double kMaxSeconds = 600.0;   // 10 Minuten je Spur (ca. 115 MB pro Spur bei 48 kHz)

    struct Track
    {
        std::vector<float> data;               // nur auf dem Message-Thread veraendern, solange nicht aktiv
        std::atomic<bool> allocated { false };
        std::atomic<int> length { 0 };
        std::atomic<int> input { 0 };          // 0 Links, 1 Rechts, 2 Summe
        std::atomic<float> gain { 1.0f };
        std::atomic<bool> mute { false };
        std::atomic<bool> recording { false };
        std::atomic<float> peak { 0.0f };
        juce::String name;
    };

    TrackRecorder()
    {
        for (int t = 0; t < kTracks; ++t) tracks[(size_t) t].name = defaultName (t);
        formats.registerBasicFormats();
    }

    static juce::String defaultName (int t) { return "Spur " + juce::String (t + 1); }

    // ------------------------------------------------------------ Message-Thread
    void prepare (double sampleRate)
    {
        if (sampleRate == rate) return;
        stop();
        rate = sampleRate;
        for (auto& t : tracks)
        {
            t.allocated.store (false);
            t.length.store (0);
            std::vector<float>().swap (t.data);
        }
        position.store (0);
    }
    double getRate() const { return rate; }

    Track& track (int i) { return tracks[(size_t) i]; }
    const Track& track (int i) const { return tracks[(size_t) i]; }

    bool ensureAllocated (int i)
    {
        auto& t = tracks[(size_t) i];
        if (t.allocated.load()) return true;
        try { t.data.assign ((size_t) (kMaxSeconds * rate), 0.0f); }
        catch (...) { return false; }
        t.allocated.store (true);
        return true;
    }

    // Startet die Aufnahme einer Spur ab der aktuellen Position (bei Position 0 wird die Spur neu begonnen).
    bool startRecord (int i)
    {
        if (! ensureAllocated (i)) return false;
        auto& t = tracks[(size_t) i];
        if (position.load() == 0)
        {
            t.length.store (0);
            std::fill (t.data.begin(), t.data.end(), 0.0f);
        }
        t.recording.store (true);
        playing.store (true);
        return true;
    }
    void stopRecord (int i) { tracks[(size_t) i].recording.store (false); }
    void play() { playing.store (true); }
    void stop()
    {
        playing.store (false);
        for (auto& t : tracks) t.recording.store (false);
    }
    void rewind() { position.store (0); }
    bool isPlaying() const { return playing.load(); }
    bool isRecording() const { for (auto& t : tracks) if (t.recording.load()) return true; return false; }
    int getPosition() const { return position.load(); }
    int getLongest() const { int m = 0; for (auto& t : tracks) m = std::max (m, t.length.load()); return m; }
    void setLatencyMs (float ms) { latencySamples.store ((int) (ms * 0.001 * rate)); }
    float getLatencyMs() const { return (float) (latencySamples.load() * 1000.0 / rate); }

    void clear (int i)
    {
        auto& t = tracks[(size_t) i];
        t.recording.store (false);
        t.length.store (0);
        if (t.allocated.load()) std::fill (t.data.begin(), t.data.end(), 0.0f);
    }

    juce::AudioBuffer<float> getAudio (int i) const
    {
        const auto& t = tracks[(size_t) i];
        const int len = t.length.load();
        juce::AudioBuffer<float> b (1, juce::jmax (1, len));
        b.clear();
        if (len > 0 && t.allocated.load()) b.copyFrom (0, 0, t.data.data(), len);
        return b;
    }

    bool saveWav (int i, const juce::File& f, juce::String& error) const
    {
        const auto& t = tracks[(size_t) i];
        const int len = t.length.load();
        if (len <= 0 || ! t.allocated.load()) { error = "Spur ist leer"; return false; }
        f.deleteFile();
        std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
        if (os == nullptr) { error = "Datei nicht beschreibbar"; return false; }
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), rate, 1, 24, {}, 0));
        if (w == nullptr) { error = "WAV-Schreiber nicht verfuegbar"; return false; }
        os.release();   // gehoert jetzt dem Writer
        const float* ch[] = { t.data.data() };
        w->writeFromFloatArrays (ch, 1, len);
        return true;
    }

    bool loadFile (int i, const juce::File& f, juce::String& error)
    {
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
        if (r == nullptr) { error = "Format nicht lesbar"; return false; }
        const double maxIn = kMaxSeconds * r->sampleRate;
        const int n = (int) juce::jmin ((double) r->lengthInSamples, maxIn);
        if (n <= 0) { error = "Datei ist leer"; return false; }
        juce::AudioBuffer<float> b ((int) r->numChannels, n);
        r->read (&b, 0, n, 0, true, true);
        std::vector<float> mono ((size_t) n, 0.0f);
        for (int c = 0; c < b.getNumChannels(); ++c)
            for (int k = 0; k < n; ++k) mono[(size_t) k] += b.getSample (c, k) / (float) b.getNumChannels();
        // gegebenenfalls auf die Wiedergaberate umrechnen (linear)
        std::vector<float> out;
        if (std::abs (r->sampleRate - rate) < 1.0) out = std::move (mono);
        else
        {
            const double ratio = r->sampleRate / rate;
            const int m = (int) ((double) n / ratio);
            out.resize ((size_t) m);
            for (int k = 0; k < m; ++k)
            {
                const double p = k * ratio; const int a = (int) p; const double fr = p - a;
                const float x0 = mono[(size_t) juce::jmin (a, n - 1)], x1 = mono[(size_t) juce::jmin (a + 1, n - 1)];
                out[(size_t) k] = (float) (x0 + (x1 - x0) * fr);
            }
        }
        if (! ensureAllocated (i)) { error = "Speicher reicht nicht"; return false; }
        auto& t = tracks[(size_t) i];
        t.recording.store (false);
        const int m = (int) juce::jmin ((size_t) out.size(), t.data.size());
        std::fill (t.data.begin(), t.data.end(), 0.0f);
        std::copy (out.begin(), out.begin() + m, t.data.begin());
        t.length.store (m);
        return true;
    }

    // ------------------------------------------------------------ Audio-Thread
    // Eingangswahl der gerade aufnehmenden Spur, sonst -1
    int recordingInput() const noexcept
    {
        for (auto& t : tracks) if (t.recording.load (std::memory_order_relaxed)) return t.input.load (std::memory_order_relaxed);
        return -1;
    }

    // L/R: Signal nach der Kette (wird aufgenommen). outL/outR: hier wird die Wiedergabe der anderen Spuren hineingemischt.
    // Rueckgabe: true, wenn outL/outR Signal enthalten.
    bool process (const float* L, const float* R, float* outL, float* outR, int n) noexcept
    {
        if (! playing.load (std::memory_order_relaxed)) return false;
        const int pos = position.load (std::memory_order_relaxed);
        const int lat = latencySamples.load (std::memory_order_relaxed);
        bool any = false;
        for (int i = 0; i < n; ++i) outL[i] = outR[i] = 0.0f;
        for (auto& t : tracks)
        {
            if (! t.allocated.load (std::memory_order_acquire)) continue;
            const int cap = (int) t.data.size();
            float* d = t.data.data();
            if (t.recording.load (std::memory_order_relaxed))
            {
                const int start = pos - lat;
                float pk = 0.0f;
                for (int i = 0; i < n; ++i)
                {
                    const int idx = start + i;
                    if (idx < 0 || idx >= cap) continue;
                    const float v = 0.5f * (L[i] + R[i]);
                    d[idx] = v;
                    pk = std::max (pk, std::abs (v));
                }
                const int end = juce::jmin (cap, start + n);
                if (end > t.length.load (std::memory_order_relaxed)) t.length.store (end, std::memory_order_relaxed);
                t.peak.store (pk, std::memory_order_relaxed);
                if (start + n >= cap) t.recording.store (false);
            }
            else
            {
                const int len = t.length.load (std::memory_order_relaxed);
                if (len <= 0) { t.peak.store (0.0f, std::memory_order_relaxed); continue; }
                const float g = t.mute.load (std::memory_order_relaxed) ? 0.0f : t.gain.load (std::memory_order_relaxed);
                float pk = 0.0f;
                for (int i = 0; i < n; ++i)
                {
                    const int idx = pos + i;
                    if (idx >= len) break;
                    const float v = d[idx] * g;
                    outL[i] += v; outR[i] += v;
                    pk = std::max (pk, std::abs (v));
                }
                t.peak.store (pk, std::memory_order_relaxed);
                any = true;
            }
        }
        const int np = pos + n;
        position.store (np, std::memory_order_relaxed);
        if (! isRecording() && np >= getLongest()) playing.store (false);   // Ende erreicht
        return any;
    }

private:
    std::array<Track, kTracks> tracks;
    std::atomic<bool> playing { false };
    std::atomic<int> position { 0 };
    std::atomic<int> latencySamples { 0 };
    double rate = 48000.0;
    juce::AudioFormatManager formats;
};
} // namespace dtm
