#include "../audioeffectx.h"
namespace aw_Dattorro
{
#include "../../../ThirdParty/Airwindows/Dattorro/Dattorro.h"
#include "../../../ThirdParty/Airwindows/Dattorro/Dattorro.cpp"
#include "../../../ThirdParty/Airwindows/Dattorro/DattorroProc.cpp"
}
AudioEffect* aw_make_Dattorro (void* cb) { return aw_Dattorro::createEffectInstance ((audioMasterCallback) cb); }
