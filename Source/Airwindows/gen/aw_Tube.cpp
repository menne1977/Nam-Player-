#include "../audioeffectx.h"
namespace aw_Tube
{
#include "../../../ThirdParty/Airwindows/Tube/Tube.h"
#include "../../../ThirdParty/Airwindows/Tube/Tube.cpp"
#include "../../../ThirdParty/Airwindows/Tube/TubeProc.cpp"
}
AudioEffect* aw_make_Tube (void* cb) { return aw_Tube::createEffectInstance ((audioMasterCallback) cb); }
