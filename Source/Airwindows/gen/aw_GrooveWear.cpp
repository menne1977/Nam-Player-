#include "../audioeffectx.h"
namespace aw_GrooveWear
{
#include "../../../ThirdParty/Airwindows/GrooveWear/GrooveWear.h"
#include "../../../ThirdParty/Airwindows/GrooveWear/GrooveWear.cpp"
#include "../../../ThirdParty/Airwindows/GrooveWear/GrooveWearProc.cpp"
}
AudioEffect* aw_make_GrooveWear (void* cb) { return aw_GrooveWear::createEffectInstance ((audioMasterCallback) cb); }
