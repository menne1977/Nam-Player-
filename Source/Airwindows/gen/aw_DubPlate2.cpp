#include "../audioeffectx.h"
namespace aw_DubPlate2
{
#include "../../../ThirdParty/Airwindows/DubPlate2/DubPlate2.h"
#include "../../../ThirdParty/Airwindows/DubPlate2/DubPlate2.cpp"
#include "../../../ThirdParty/Airwindows/DubPlate2/DubPlate2Proc.cpp"
}
AudioEffect* aw_make_DubPlate2 (void* cb) { return aw_DubPlate2::createEffectInstance ((audioMasterCallback) cb); }
