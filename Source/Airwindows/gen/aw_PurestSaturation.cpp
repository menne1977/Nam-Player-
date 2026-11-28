#include "../audioeffectx.h"
namespace aw_PurestSaturation
{
#include "../../../ThirdParty/Airwindows/PurestSaturation/PurestSaturation.h"
#include "../../../ThirdParty/Airwindows/PurestSaturation/PurestSaturation.cpp"
#include "../../../ThirdParty/Airwindows/PurestSaturation/PurestSaturationProc.cpp"
}
AudioEffect* aw_make_PurestSaturation (void* cb) { return aw_PurestSaturation::createEffectInstance ((audioMasterCallback) cb); }
