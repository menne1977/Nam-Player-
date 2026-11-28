#include "../audioeffectx.h"
namespace aw_Dubly2
{
#include "../../../ThirdParty/Airwindows/Dubly2/Dubly2.h"
#include "../../../ThirdParty/Airwindows/Dubly2/Dubly2.cpp"
#include "../../../ThirdParty/Airwindows/Dubly2/Dubly2Proc.cpp"
}
AudioEffect* aw_make_Dubly2 (void* cb) { return aw_Dubly2::createEffectInstance ((audioMasterCallback) cb); }
