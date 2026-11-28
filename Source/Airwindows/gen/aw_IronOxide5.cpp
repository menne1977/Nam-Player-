#include "../audioeffectx.h"
namespace aw_IronOxide5
{
#include "../../../ThirdParty/Airwindows/IronOxide5/IronOxide5.h"
#include "../../../ThirdParty/Airwindows/IronOxide5/IronOxide5.cpp"
#include "../../../ThirdParty/Airwindows/IronOxide5/IronOxide5Proc.cpp"
}
AudioEffect* aw_make_IronOxide5 (void* cb) { return aw_IronOxide5::createEffectInstance ((audioMasterCallback) cb); }
