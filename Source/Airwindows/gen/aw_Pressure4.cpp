#include "../audioeffectx.h"
namespace aw_Pressure4
{
#include "../../../ThirdParty/Airwindows/Pressure4/Pressure4.h"
#include "../../../ThirdParty/Airwindows/Pressure4/Pressure4.cpp"
#include "../../../ThirdParty/Airwindows/Pressure4/Pressure4Proc.cpp"
}
AudioEffect* aw_make_Pressure4 (void* cb) { return aw_Pressure4::createEffectInstance ((audioMasterCallback) cb); }
