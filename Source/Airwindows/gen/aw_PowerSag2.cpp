#include "../audioeffectx.h"
namespace aw_PowerSag2
{
#include "../../../ThirdParty/Airwindows/PowerSag2/PowerSag2.h"
#include "../../../ThirdParty/Airwindows/PowerSag2/PowerSag2.cpp"
#include "../../../ThirdParty/Airwindows/PowerSag2/PowerSag2Proc.cpp"
}
AudioEffect* aw_make_PowerSag2 (void* cb) { return aw_PowerSag2::createEffectInstance ((audioMasterCallback) cb); }
