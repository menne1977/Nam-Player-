#include "../audioeffectx.h"
namespace aw_Galactic3
{
#include "../../../ThirdParty/Airwindows/Galactic3/Galactic3.h"
#include "../../../ThirdParty/Airwindows/Galactic3/Galactic3.cpp"
#include "../../../ThirdParty/Airwindows/Galactic3/Galactic3Proc.cpp"
}
AudioEffect* aw_make_Galactic3 (void* cb) { return aw_Galactic3::createEffectInstance ((audioMasterCallback) cb); }
