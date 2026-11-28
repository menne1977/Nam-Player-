#include "../audioeffectx.h"
namespace aw_Air3
{
#include "../../../ThirdParty/Airwindows/Air3/Air3.h"
#include "../../../ThirdParty/Airwindows/Air3/Air3.cpp"
#include "../../../ThirdParty/Airwindows/Air3/Air3Proc.cpp"
}
AudioEffect* aw_make_Air3 (void* cb) { return aw_Air3::createEffectInstance ((audioMasterCallback) cb); }
