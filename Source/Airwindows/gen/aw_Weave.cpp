#include "../audioeffectx.h"
namespace aw_Weave
{
#include "../../../ThirdParty/Airwindows/Weave/Weave.h"
#include "../../../ThirdParty/Airwindows/Weave/Weave.cpp"
#include "../../../ThirdParty/Airwindows/Weave/WeaveProc.cpp"
}
AudioEffect* aw_make_Weave (void* cb) { return aw_Weave::createEffectInstance ((audioMasterCallback) cb); }
