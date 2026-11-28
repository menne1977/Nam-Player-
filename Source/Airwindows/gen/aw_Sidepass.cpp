#include "../audioeffectx.h"
namespace aw_Sidepass
{
#include "../../../ThirdParty/Airwindows/Sidepass/Sidepass.h"
#include "../../../ThirdParty/Airwindows/Sidepass/Sidepass.cpp"
#include "../../../ThirdParty/Airwindows/Sidepass/SidepassProc.cpp"
}
AudioEffect* aw_make_Sidepass (void* cb) { return aw_Sidepass::createEffectInstance ((audioMasterCallback) cb); }
