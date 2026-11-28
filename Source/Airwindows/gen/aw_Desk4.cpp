#include "../audioeffectx.h"
namespace aw_Desk4
{
#include "../../../ThirdParty/Airwindows/Desk4/Desk4.h"
#include "../../../ThirdParty/Airwindows/Desk4/Desk4.cpp"
#include "../../../ThirdParty/Airwindows/Desk4/Desk4Proc.cpp"
}
AudioEffect* aw_make_Desk4 (void* cb) { return aw_Desk4::createEffectInstance ((audioMasterCallback) cb); }
