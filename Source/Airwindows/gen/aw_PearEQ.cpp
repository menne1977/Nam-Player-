#include "../audioeffectx.h"
namespace aw_PearEQ
{
#include "../../../ThirdParty/Airwindows/PearEQ/PearEQ.h"
#include "../../../ThirdParty/Airwindows/PearEQ/PearEQ.cpp"
#include "../../../ThirdParty/Airwindows/PearEQ/PearEQProc.cpp"
}
AudioEffect* aw_make_PearEQ (void* cb) { return aw_PearEQ::createEffectInstance ((audioMasterCallback) cb); }
