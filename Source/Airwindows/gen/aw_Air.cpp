#include "../audioeffectx.h"
namespace aw_Air
{
#include "../../../ThirdParty/Airwindows/Air/Air.h"
#include "../../../ThirdParty/Airwindows/Air/Air.cpp"
#include "../../../ThirdParty/Airwindows/Air/AirProc.cpp"
}
AudioEffect* aw_make_Air (void* cb) { return aw_Air::createEffectInstance ((audioMasterCallback) cb); }
