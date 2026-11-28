#include "../audioeffectx.h"
namespace aw_Pressure6
{
#include "../../../ThirdParty/Airwindows/Pressure6/Pressure6.h"
#include "../../../ThirdParty/Airwindows/Pressure6/Pressure6.cpp"
#include "../../../ThirdParty/Airwindows/Pressure6/Pressure6Proc.cpp"
}
AudioEffect* aw_make_Pressure6 (void* cb) { return aw_Pressure6::createEffectInstance ((audioMasterCallback) cb); }
