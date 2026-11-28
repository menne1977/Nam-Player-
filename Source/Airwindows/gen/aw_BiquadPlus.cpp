#include "../audioeffectx.h"
namespace aw_BiquadPlus
{
#include "../../../ThirdParty/Airwindows/BiquadPlus/BiquadPlus.h"
#include "../../../ThirdParty/Airwindows/BiquadPlus/BiquadPlus.cpp"
#include "../../../ThirdParty/Airwindows/BiquadPlus/BiquadPlusProc.cpp"
}
AudioEffect* aw_make_BiquadPlus (void* cb) { return aw_BiquadPlus::createEffectInstance ((audioMasterCallback) cb); }
