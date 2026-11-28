#include "../audioeffectx.h"
namespace aw_Holt
{
#include "../../../ThirdParty/Airwindows/Holt/Holt.h"
#include "../../../ThirdParty/Airwindows/Holt/Holt.cpp"
#include "../../../ThirdParty/Airwindows/Holt/HoltProc.cpp"
}
AudioEffect* aw_make_Holt (void* cb) { return aw_Holt::createEffectInstance ((audioMasterCallback) cb); }
