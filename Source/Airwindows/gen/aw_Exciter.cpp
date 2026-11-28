#include "../audioeffectx.h"
namespace aw_Exciter
{
#include "../../../ThirdParty/Airwindows/Exciter/Exciter.h"
#include "../../../ThirdParty/Airwindows/Exciter/Exciter.cpp"
#include "../../../ThirdParty/Airwindows/Exciter/ExciterProc.cpp"
}
AudioEffect* aw_make_Exciter (void* cb) { return aw_Exciter::createEffectInstance ((audioMasterCallback) cb); }
