#include "../audioeffectx.h"
namespace aw_Distance2
{
#include "../../../ThirdParty/Airwindows/Distance2/Distance2.h"
#include "../../../ThirdParty/Airwindows/Distance2/Distance2.cpp"
#include "../../../ThirdParty/Airwindows/Distance2/Distance2Proc.cpp"
}
AudioEffect* aw_make_Distance2 (void* cb) { return aw_Distance2::createEffectInstance ((audioMasterCallback) cb); }
