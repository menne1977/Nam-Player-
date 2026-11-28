#include "../audioeffectx.h"
namespace aw_PitchNasty
{
#include "../../../ThirdParty/Airwindows/PitchNasty/PitchNasty.h"
#include "../../../ThirdParty/Airwindows/PitchNasty/PitchNasty.cpp"
#include "../../../ThirdParty/Airwindows/PitchNasty/PitchNastyProc.cpp"
}
AudioEffect* aw_make_PitchNasty (void* cb) { return aw_PitchNasty::createEffectInstance ((audioMasterCallback) cb); }
