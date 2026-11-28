#include "../audioeffectx.h"
namespace aw_CansAW
{
#include "../../../ThirdParty/Airwindows/CansAW/CansAW.h"
#include "../../../ThirdParty/Airwindows/CansAW/CansAW.cpp"
#include "../../../ThirdParty/Airwindows/CansAW/CansAWProc.cpp"
}
AudioEffect* aw_make_CansAW (void* cb) { return aw_CansAW::createEffectInstance ((audioMasterCallback) cb); }
