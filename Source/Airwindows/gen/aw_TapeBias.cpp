#include "../audioeffectx.h"
namespace aw_TapeBias
{
#include "../../../ThirdParty/Airwindows/TapeBias/TapeBias.h"
#include "../../../ThirdParty/Airwindows/TapeBias/TapeBias.cpp"
#include "../../../ThirdParty/Airwindows/TapeBias/TapeBiasProc.cpp"
}
AudioEffect* aw_make_TapeBias (void* cb) { return aw_TapeBias::createEffectInstance ((audioMasterCallback) cb); }
