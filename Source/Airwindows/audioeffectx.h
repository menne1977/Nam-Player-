// Minimale Nachbildung des VST2-SDK-Teils, den Airwindows-Effekte brauchen (kein Steinberg-Code).
// Airwindows-Effekte stehen unter der MIT-Lizenz (Chris Johnson).
#pragma once
#define __audioeffect__ 1
#include <set>
#include <string>
#include <cmath>
#include <math.h>
#include <cstring>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <algorithm>

typedef int32_t VstInt32;
typedef intptr_t VstIntPtr;
struct VstEvents;
typedef VstIntPtr (*audioMasterCallback) (void*, VstInt32, VstInt32, VstIntPtr, void*, float);

enum { kVstMaxProgNameLen = 24, kVstMaxParamStrLen = 8, kVstMaxNameLen = 64, kVstMaxLabelLen = 64,
       kVstMaxShortLabelLen = 8, kVstMaxCategLabelLen = 24, kVstMaxFileNameLen = 100,
       kVstMaxEffectNameLen = 32, kVstMaxProductStrLen = 64, kVstMaxVendorStrLen = 64 };
enum VstPlugCategory { kPlugCategUnknown = 0, kPlugCategEffect, kPlugCategSynth, kPlugCategAnalysis, kPlugCategMastering,
                       kPlugCategSpacializer, kPlugCategRoomFx, kPlugSurroundFx, kPlugCategRestoration, kPlugCategOfflineProcess,
                       kPlugCategShell, kPlugCategGenerator };

inline char* vst_strncpy (char* dst, const char* src, size_t maxLen) { std::strncpy (dst, src, maxLen); dst[maxLen] = 0; return dst; }
inline char* vst_strncat (char* dst, const char* src, size_t maxLen) { std::strncat (dst, src, maxLen); return dst; }

inline void float2string (float value, char* text, VstInt32 maxLen) { std::snprintf (text, (size_t) maxLen, "%.2f", (double) value); }
inline void dB2string (float value, char* text, VstInt32 maxLen)
{
    if (value <= 0.0f) vst_strncpy (text, "-inf", (size_t) maxLen);
    else std::snprintf (text, (size_t) maxLen, "%.1f", 20.0 * std::log10 ((double) value));
}
inline void int2string (VstInt32 value, char* text, VstInt32 maxLen) { std::snprintf (text, (size_t) maxLen, "%d", (int) value); }
inline void Hz2string (float samples, char* text, VstInt32 maxLen) { std::snprintf (text, (size_t) maxLen, "%.0f", (double) samples); }
inline void ms2string (float samples, char* text, VstInt32 maxLen) { std::snprintf (text, (size_t) maxLen, "%.1f", (double) samples); }

class AudioEffect
{
public:
    AudioEffect (audioMasterCallback, VstInt32 numPrograms, VstInt32 numParams) : nPrograms (numPrograms), nParams (numParams) {}
    virtual ~AudioEffect() = default;
    virtual void setParameter (VstInt32, float) {}
    virtual float getParameter (VstInt32) { return 0.0f; }
    virtual void processReplacing (float**, float**, VstInt32) {}
    virtual void processDoubleReplacing (double**, double**, VstInt32) {}
    void setNumInputs (VstInt32 n) { nIn = n; }
    void setNumOutputs (VstInt32 n) { nOut = n; }
    void setUniqueID (VstInt32) {}
    void canProcessReplacing (bool = true) {}
    void canDoubleReplacing (bool = true) {}
    void programsAreChunks (bool = true) {}
    void setInitialDelay (VstInt32 d) { initialDelay = d; }
    void noTail (bool = true) {}
    void isSynth (bool = true) {}
    void setEditor (void*) {}
    void setSampleRateValue (double s) { sampleRate = s; }
    double getSampleRate() const { return sampleRate; }
    float getSampleRateF() const { return (float) sampleRate; }
    VstInt32 getBlockSize() const { return 512; }
    VstInt32 getNumParams() const { return nParams; }
    void setParameterAutomated (VstInt32 i, float v) { setParameter (i, v); }
    VstInt32 nPrograms = 0, nParams = 0, nIn = 2, nOut = 2, initialDelay = 0;
    double sampleRate = 44100.0;
};

class AudioEffectX : public AudioEffect
{
public:
    using AudioEffect::AudioEffect;
    virtual bool getEffectName (char*) { return false; }
    virtual VstPlugCategory getPlugCategory() { return kPlugCategEffect; }
    virtual bool getProductString (char*) { return false; }
    virtual bool getVendorString (char*) { return false; }
    virtual VstInt32 getVendorVersion() { return 1000; }
    virtual void getProgramName (char*) {}
    virtual void setProgramName (char*) {}
    virtual VstInt32 getChunk (void**, bool) { return 0; }
    virtual VstInt32 setChunk (void*, VstInt32, bool) { return 0; }
    virtual void getParameterLabel (VstInt32, char*) {}
    virtual void getParameterName (VstInt32, char*) {}
    virtual void getParameterDisplay (VstInt32, char*) {}
    virtual VstInt32 canDo (char*) { return 0; }
    virtual bool canParameterBeAutomated (VstInt32) { return true; }
    virtual bool string2parameter (VstInt32, char*) { return false; }
};

typedef AudioEffect* (*AwFactory) (audioMasterCallback);
