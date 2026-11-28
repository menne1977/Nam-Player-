#include "../audioeffectx.h"
namespace aw_Pafnuty
{
#include "../../../ThirdParty/Airwindows/Pafnuty/Pafnuty.h"
#include "../../../ThirdParty/Airwindows/Pafnuty/Pafnuty.cpp"
#include "../../../ThirdParty/Airwindows/Pafnuty/PafnutyProc.cpp"
}
AudioEffect* aw_make_Pafnuty (void* cb) { return aw_Pafnuty::createEffectInstance ((audioMasterCallback) cb); }
