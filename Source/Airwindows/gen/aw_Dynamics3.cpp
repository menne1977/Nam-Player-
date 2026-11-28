#include "../audioeffectx.h"
namespace aw_Dynamics3
{
#include "../../../ThirdParty/Airwindows/Dynamics3/Dynamics3.h"
#include "../../../ThirdParty/Airwindows/Dynamics3/Dynamics3.cpp"
#include "../../../ThirdParty/Airwindows/Dynamics3/Dynamics3Proc.cpp"
}
AudioEffect* aw_make_Dynamics3 (void* cb) { return aw_Dynamics3::createEffectInstance ((audioMasterCallback) cb); }
