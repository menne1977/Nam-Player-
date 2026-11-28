#include "../audioeffectx.h"
namespace aw_Silken
{
#include "../../../ThirdParty/Airwindows/Silken/Silken.h"
#include "../../../ThirdParty/Airwindows/Silken/Silken.cpp"
#include "../../../ThirdParty/Airwindows/Silken/SilkenProc.cpp"
}
AudioEffect* aw_make_Silken (void* cb) { return aw_Silken::createEffectInstance ((audioMasterCallback) cb); }
