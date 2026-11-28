#include "../audioeffectx.h"
namespace aw_Dynamics
{
#include "../../../ThirdParty/Airwindows/Dynamics/Dynamics.h"
#include "../../../ThirdParty/Airwindows/Dynamics/Dynamics.cpp"
#include "../../../ThirdParty/Airwindows/Dynamics/DynamicsProc.cpp"
}
AudioEffect* aw_make_Dynamics (void* cb) { return aw_Dynamics::createEffectInstance ((audioMasterCallback) cb); }
