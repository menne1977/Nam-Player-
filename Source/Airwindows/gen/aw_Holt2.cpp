#include "../audioeffectx.h"
namespace aw_Holt2
{
#include "../../../ThirdParty/Airwindows/Holt2/Holt2.h"
#include "../../../ThirdParty/Airwindows/Holt2/Holt2.cpp"
#include "../../../ThirdParty/Airwindows/Holt2/Holt2Proc.cpp"
}
AudioEffect* aw_make_Holt2 (void* cb) { return aw_Holt2::createEffectInstance ((audioMasterCallback) cb); }
