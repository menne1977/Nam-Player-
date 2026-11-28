#include "../audioeffectx.h"
namespace aw_Density3
{
#include "../../../ThirdParty/Airwindows/Density3/Density3.h"
#include "../../../ThirdParty/Airwindows/Density3/Density3.cpp"
#include "../../../ThirdParty/Airwindows/Density3/Density3Proc.cpp"
}
AudioEffect* aw_make_Density3 (void* cb) { return aw_Density3::createEffectInstance ((audioMasterCallback) cb); }
