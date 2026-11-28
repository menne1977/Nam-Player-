#include "../audioeffectx.h"
namespace aw_Logical4
{
#include "../../../ThirdParty/Airwindows/Logical4/Logical4.h"
#include "../../../ThirdParty/Airwindows/Logical4/Logical4.cpp"
#include "../../../ThirdParty/Airwindows/Logical4/Logical4Proc.cpp"
}
AudioEffect* aw_make_Logical4 (void* cb) { return aw_Logical4::createEffectInstance ((audioMasterCallback) cb); }
