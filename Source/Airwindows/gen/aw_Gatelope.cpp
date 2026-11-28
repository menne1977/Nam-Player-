#include "../audioeffectx.h"
namespace aw_Gatelope
{
#include "../../../ThirdParty/Airwindows/Gatelope/Gatelope.h"
#include "../../../ThirdParty/Airwindows/Gatelope/Gatelope.cpp"
#include "../../../ThirdParty/Airwindows/Gatelope/GatelopeProc.cpp"
}
AudioEffect* aw_make_Gatelope (void* cb) { return aw_Gatelope::createEffectInstance ((audioMasterCallback) cb); }
