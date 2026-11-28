#include "../audioeffectx.h"
namespace aw_Dynamics2
{
#include "../../../ThirdParty/Airwindows/Dynamics2/Dynamics2.h"
#include "../../../ThirdParty/Airwindows/Dynamics2/Dynamics2.cpp"
#include "../../../ThirdParty/Airwindows/Dynamics2/Dynamics2Proc.cpp"
}
AudioEffect* aw_make_Dynamics2 (void* cb) { return aw_Dynamics2::createEffectInstance ((audioMasterCallback) cb); }
