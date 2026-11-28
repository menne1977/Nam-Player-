#include "../audioeffectx.h"
namespace aw_Infinity
{
#include "../../../ThirdParty/Airwindows/Infinity/Infinity.h"
#include "../../../ThirdParty/Airwindows/Infinity/Infinity.cpp"
#include "../../../ThirdParty/Airwindows/Infinity/InfinityProc.cpp"
}
AudioEffect* aw_make_Infinity (void* cb) { return aw_Infinity::createEffectInstance ((audioMasterCallback) cb); }
