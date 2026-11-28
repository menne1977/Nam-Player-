#include "../audioeffectx.h"
namespace aw_Spiral3
{
#include "../../../ThirdParty/Airwindows/Spiral3/Spiral3.h"
#include "../../../ThirdParty/Airwindows/Spiral3/Spiral3.cpp"
#include "../../../ThirdParty/Airwindows/Spiral3/Spiral3Proc.cpp"
}
AudioEffect* aw_make_Spiral3 (void* cb) { return aw_Spiral3::createEffectInstance ((audioMasterCallback) cb); }
