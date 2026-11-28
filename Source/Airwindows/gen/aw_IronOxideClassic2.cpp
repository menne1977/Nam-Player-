#include "../audioeffectx.h"
namespace aw_IronOxideClassic2
{
#include "../../../ThirdParty/Airwindows/IronOxideClassic2/IronOxideClassic2.h"
#include "../../../ThirdParty/Airwindows/IronOxideClassic2/IronOxideClassic2.cpp"
#include "../../../ThirdParty/Airwindows/IronOxideClassic2/IronOxideClassic2Proc.cpp"
}
AudioEffect* aw_make_IronOxideClassic2 (void* cb) { return aw_IronOxideClassic2::createEffectInstance ((audioMasterCallback) cb); }
