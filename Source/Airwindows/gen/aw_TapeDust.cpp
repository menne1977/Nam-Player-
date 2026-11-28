#include "../audioeffectx.h"
namespace aw_TapeDust
{
#include "../../../ThirdParty/Airwindows/TapeDust/TapeDust.h"
#include "../../../ThirdParty/Airwindows/TapeDust/TapeDust.cpp"
#include "../../../ThirdParty/Airwindows/TapeDust/TapeDustProc.cpp"
}
AudioEffect* aw_make_TapeDust (void* cb) { return aw_TapeDust::createEffectInstance ((audioMasterCallback) cb); }
