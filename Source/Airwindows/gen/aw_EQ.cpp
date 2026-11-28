#include "../audioeffectx.h"
namespace aw_EQ
{
#include "../../../ThirdParty/Airwindows/EQ/EQ.h"
#include "../../../ThirdParty/Airwindows/EQ/EQ.cpp"
#include "../../../ThirdParty/Airwindows/EQ/EQProc.cpp"
}
AudioEffect* aw_make_EQ (void* cb) { return aw_EQ::createEffectInstance ((audioMasterCallback) cb); }
