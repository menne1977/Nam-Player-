#include "../audioeffectx.h"
namespace aw_Elation
{
#include "../../../ThirdParty/Airwindows/Elation/Elation.h"
#include "../../../ThirdParty/Airwindows/Elation/Elation.cpp"
#include "../../../ThirdParty/Airwindows/Elation/ElationProc.cpp"
}
AudioEffect* aw_make_Elation (void* cb) { return aw_Elation::createEffectInstance ((audioMasterCallback) cb); }
