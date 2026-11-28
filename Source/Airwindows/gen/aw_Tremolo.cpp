#include "../audioeffectx.h"
namespace aw_Tremolo
{
#include "../../../ThirdParty/Airwindows/Tremolo/Tremolo.h"
#include "../../../ThirdParty/Airwindows/Tremolo/Tremolo.cpp"
#include "../../../ThirdParty/Airwindows/Tremolo/TremoloProc.cpp"
}
AudioEffect* aw_make_Tremolo (void* cb) { return aw_Tremolo::createEffectInstance ((audioMasterCallback) cb); }
