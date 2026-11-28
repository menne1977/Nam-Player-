#include "../audioeffectx.h"
namespace aw_MackEQ
{
#include "../../../ThirdParty/Airwindows/MackEQ/MackEQ.h"
#include "../../../ThirdParty/Airwindows/MackEQ/MackEQ.cpp"
#include "../../../ThirdParty/Airwindows/MackEQ/MackEQProc.cpp"
}
AudioEffect* aw_make_MackEQ (void* cb) { return aw_MackEQ::createEffectInstance ((audioMasterCallback) cb); }
