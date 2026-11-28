#include "../audioeffectx.h"
namespace aw_Slew3
{
#include "../../../ThirdParty/Airwindows/Slew3/Slew3.h"
#include "../../../ThirdParty/Airwindows/Slew3/Slew3.cpp"
#include "../../../ThirdParty/Airwindows/Slew3/Slew3Proc.cpp"
}
AudioEffect* aw_make_Slew3 (void* cb) { return aw_Slew3::createEffectInstance ((audioMasterCallback) cb); }
