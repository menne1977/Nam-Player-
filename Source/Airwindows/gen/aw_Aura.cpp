#include "../audioeffectx.h"
namespace aw_Aura
{
#include "../../../ThirdParty/Airwindows/Aura/Aura.h"
#include "../../../ThirdParty/Airwindows/Aura/Aura.cpp"
#include "../../../ThirdParty/Airwindows/Aura/AuraProc.cpp"
}
AudioEffect* aw_make_Aura (void* cb) { return aw_Aura::createEffectInstance ((audioMasterCallback) cb); }
