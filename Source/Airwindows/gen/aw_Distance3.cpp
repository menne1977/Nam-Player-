#include "../audioeffectx.h"
namespace aw_Distance3
{
#include "../../../ThirdParty/Airwindows/Distance3/Distance3.h"
#include "../../../ThirdParty/Airwindows/Distance3/Distance3.cpp"
#include "../../../ThirdParty/Airwindows/Distance3/Distance3Proc.cpp"
}
AudioEffect* aw_make_Distance3 (void* cb) { return aw_Distance3::createEffectInstance ((audioMasterCallback) cb); }
