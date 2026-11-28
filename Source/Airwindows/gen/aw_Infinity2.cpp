#include "../audioeffectx.h"
namespace aw_Infinity2
{
#include "../../../ThirdParty/Airwindows/Infinity2/Infinity2.h"
#include "../../../ThirdParty/Airwindows/Infinity2/Infinity2.cpp"
#include "../../../ThirdParty/Airwindows/Infinity2/Infinity2Proc.cpp"
}
AudioEffect* aw_make_Infinity2 (void* cb) { return aw_Infinity2::createEffectInstance ((audioMasterCallback) cb); }
