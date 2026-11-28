#include "../audioeffectx.h"
namespace aw_Dubly
{
#include "../../../ThirdParty/Airwindows/Dubly/Dubly.h"
#include "../../../ThirdParty/Airwindows/Dubly/Dubly.cpp"
#include "../../../ThirdParty/Airwindows/Dubly/DublyProc.cpp"
}
AudioEffect* aw_make_Dubly (void* cb) { return aw_Dubly::createEffectInstance ((audioMasterCallback) cb); }
