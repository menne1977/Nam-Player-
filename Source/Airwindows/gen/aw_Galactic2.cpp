#include "../audioeffectx.h"
namespace aw_Galactic2
{
#include "../../../ThirdParty/Airwindows/Galactic2/Galactic2.h"
#include "../../../ThirdParty/Airwindows/Galactic2/Galactic2.cpp"
#include "../../../ThirdParty/Airwindows/Galactic2/Galactic2Proc.cpp"
}
AudioEffect* aw_make_Galactic2 (void* cb) { return aw_Galactic2::createEffectInstance ((audioMasterCallback) cb); }
