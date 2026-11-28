#include "../audioeffectx.h"
namespace aw_PowerSag
{
#include "../../../ThirdParty/Airwindows/PowerSag/PowerSag.h"
#include "../../../ThirdParty/Airwindows/PowerSag/PowerSag.cpp"
#include "../../../ThirdParty/Airwindows/PowerSag/PowerSagProc.cpp"
}
AudioEffect* aw_make_PowerSag (void* cb) { return aw_PowerSag::createEffectInstance ((audioMasterCallback) cb); }
