#include "../audioeffectx.h"
namespace aw_ResEQ
{
#include "../../../ThirdParty/Airwindows/ResEQ/ResEQ.h"
#include "../../../ThirdParty/Airwindows/ResEQ/ResEQ.cpp"
#include "../../../ThirdParty/Airwindows/ResEQ/ResEQProc.cpp"
}
AudioEffect* aw_make_ResEQ (void* cb) { return aw_ResEQ::createEffectInstance ((audioMasterCallback) cb); }
