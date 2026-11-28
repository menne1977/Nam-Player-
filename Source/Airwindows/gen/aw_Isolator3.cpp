#include "../audioeffectx.h"
namespace aw_Isolator3
{
#include "../../../ThirdParty/Airwindows/Isolator3/Isolator3.h"
#include "../../../ThirdParty/Airwindows/Isolator3/Isolator3.cpp"
#include "../../../ThirdParty/Airwindows/Isolator3/Isolator3Proc.cpp"
}
AudioEffect* aw_make_Isolator3 (void* cb) { return aw_Isolator3::createEffectInstance ((audioMasterCallback) cb); }
