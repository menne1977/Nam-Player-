#include "../audioeffectx.h"
namespace aw_PitchDelay
{
#include "../../../ThirdParty/Airwindows/PitchDelay/PitchDelay.h"
#include "../../../ThirdParty/Airwindows/PitchDelay/PitchDelay.cpp"
#include "../../../ThirdParty/Airwindows/PitchDelay/PitchDelayProc.cpp"
}
AudioEffect* aw_make_PitchDelay (void* cb) { return aw_PitchDelay::createEffectInstance ((audioMasterCallback) cb); }
