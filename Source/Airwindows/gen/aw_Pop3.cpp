#include "../audioeffectx.h"
namespace aw_Pop3
{
#include "../../../ThirdParty/Airwindows/Pop3/Pop3.h"
#include "../../../ThirdParty/Airwindows/Pop3/Pop3.cpp"
#include "../../../ThirdParty/Airwindows/Pop3/Pop3Proc.cpp"
}
AudioEffect* aw_make_Pop3 (void* cb) { return aw_Pop3::createEffectInstance ((audioMasterCallback) cb); }
