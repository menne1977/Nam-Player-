#include "../audioeffectx.h"
namespace aw_Swell
{
#include "../../../ThirdParty/Airwindows/Swell/Swell.h"
#include "../../../ThirdParty/Airwindows/Swell/Swell.cpp"
#include "../../../ThirdParty/Airwindows/Swell/SwellProc.cpp"
}
AudioEffect* aw_make_Swell (void* cb) { return aw_Swell::createEffectInstance ((audioMasterCallback) cb); }
