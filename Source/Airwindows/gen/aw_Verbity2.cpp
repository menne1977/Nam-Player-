#include "../audioeffectx.h"
namespace aw_Verbity2
{
#include "../../../ThirdParty/Airwindows/Verbity2/Verbity2.h"
#include "../../../ThirdParty/Airwindows/Verbity2/Verbity2.cpp"
#include "../../../ThirdParty/Airwindows/Verbity2/Verbity2Proc.cpp"
}
AudioEffect* aw_make_Verbity2 (void* cb) { return aw_Verbity2::createEffectInstance ((audioMasterCallback) cb); }
