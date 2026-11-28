#include "../audioeffectx.h"
namespace aw_Spiral2
{
#include "../../../ThirdParty/Airwindows/Spiral2/Spiral2.h"
#include "../../../ThirdParty/Airwindows/Spiral2/Spiral2.cpp"
#include "../../../ThirdParty/Airwindows/Spiral2/Spiral2Proc.cpp"
}
AudioEffect* aw_make_Spiral2 (void* cb) { return aw_Spiral2::createEffectInstance ((audioMasterCallback) cb); }
