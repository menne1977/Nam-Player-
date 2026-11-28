#include "../audioeffectx.h"
namespace aw_FatEQ
{
#include "../../../ThirdParty/Airwindows/FatEQ/FatEQ.h"
#include "../../../ThirdParty/Airwindows/FatEQ/FatEQ.cpp"
#include "../../../ThirdParty/Airwindows/FatEQ/FatEQProc.cpp"
}
AudioEffect* aw_make_FatEQ (void* cb) { return aw_FatEQ::createEffectInstance ((audioMasterCallback) cb); }
