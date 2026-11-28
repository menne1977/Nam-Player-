#include "../audioeffectx.h"
namespace aw_Echojam
{
#include "../../../ThirdParty/Airwindows/Echojam/Echojam.h"
#include "../../../ThirdParty/Airwindows/Echojam/Echojam.cpp"
#include "../../../ThirdParty/Airwindows/Echojam/EchojamProc.cpp"
}
AudioEffect* aw_make_Echojam (void* cb) { return aw_Echojam::createEffectInstance ((audioMasterCallback) cb); }
