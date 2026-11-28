#include "../audioeffectx.h"
namespace aw_PurestAir
{
#include "../../../ThirdParty/Airwindows/PurestAir/PurestAir.h"
#include "../../../ThirdParty/Airwindows/PurestAir/PurestAir.cpp"
#include "../../../ThirdParty/Airwindows/PurestAir/PurestAirProc.cpp"
}
AudioEffect* aw_make_PurestAir (void* cb) { return aw_PurestAir::createEffectInstance ((audioMasterCallback) cb); }
