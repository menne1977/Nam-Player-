#include "../audioeffectx.h"
namespace aw_Mackity
{
#include "../../../ThirdParty/Airwindows/Mackity/Mackity.h"
#include "../../../ThirdParty/Airwindows/Mackity/Mackity.cpp"
#include "../../../ThirdParty/Airwindows/Mackity/MackityProc.cpp"
}
AudioEffect* aw_make_Mackity (void* cb) { return aw_Mackity::createEffectInstance ((audioMasterCallback) cb); }
