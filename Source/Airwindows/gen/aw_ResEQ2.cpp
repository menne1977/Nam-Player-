#include "../audioeffectx.h"
namespace aw_ResEQ2
{
#include "../../../ThirdParty/Airwindows/ResEQ2/ResEQ2.h"
#include "../../../ThirdParty/Airwindows/ResEQ2/ResEQ2.cpp"
#include "../../../ThirdParty/Airwindows/ResEQ2/ResEQ2Proc.cpp"
}
AudioEffect* aw_make_ResEQ2 (void* cb) { return aw_ResEQ2::createEffectInstance ((audioMasterCallback) cb); }
