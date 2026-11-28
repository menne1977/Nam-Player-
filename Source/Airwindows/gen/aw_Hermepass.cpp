#include "../audioeffectx.h"
namespace aw_Hermepass
{
#include "../../../ThirdParty/Airwindows/Hermepass/Hermepass.h"
#include "../../../ThirdParty/Airwindows/Hermepass/Hermepass.cpp"
#include "../../../ThirdParty/Airwindows/Hermepass/HermepassProc.cpp"
}
AudioEffect* aw_make_Hermepass (void* cb) { return aw_Hermepass::createEffectInstance ((audioMasterCallback) cb); }
