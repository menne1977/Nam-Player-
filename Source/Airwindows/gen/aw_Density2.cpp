#include "../audioeffectx.h"
namespace aw_Density2
{
#include "../../../ThirdParty/Airwindows/Density2/Density2.h"
#include "../../../ThirdParty/Airwindows/Density2/Density2.cpp"
#include "../../../ThirdParty/Airwindows/Density2/Density2Proc.cpp"
}
AudioEffect* aw_make_Density2 (void* cb) { return aw_Density2::createEffectInstance ((audioMasterCallback) cb); }
