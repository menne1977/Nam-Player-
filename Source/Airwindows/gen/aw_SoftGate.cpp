#include "../audioeffectx.h"
namespace aw_SoftGate
{
#include "../../../ThirdParty/Airwindows/SoftGate/SoftGate.h"
#include "../../../ThirdParty/Airwindows/SoftGate/SoftGate.cpp"
#include "../../../ThirdParty/Airwindows/SoftGate/SoftGateProc.cpp"
}
AudioEffect* aw_make_SoftGate (void* cb) { return aw_SoftGate::createEffectInstance ((audioMasterCallback) cb); }
