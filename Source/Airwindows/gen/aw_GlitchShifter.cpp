#include "../audioeffectx.h"
namespace aw_GlitchShifter
{
#include "../../../ThirdParty/Airwindows/GlitchShifter/GlitchShifter.h"
#include "../../../ThirdParty/Airwindows/GlitchShifter/GlitchShifter.cpp"
#include "../../../ThirdParty/Airwindows/GlitchShifter/GlitchShifterProc.cpp"
}
AudioEffect* aw_make_GlitchShifter (void* cb) { return aw_GlitchShifter::createEffectInstance ((audioMasterCallback) cb); }
