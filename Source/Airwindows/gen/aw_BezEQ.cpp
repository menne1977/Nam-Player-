#include "../audioeffectx.h"
namespace aw_BezEQ
{
#include "../../../ThirdParty/Airwindows/BezEQ/BezEQ.h"
#include "../../../ThirdParty/Airwindows/BezEQ/BezEQ.cpp"
#include "../../../ThirdParty/Airwindows/BezEQ/BezEQProc.cpp"
}
AudioEffect* aw_make_BezEQ (void* cb) { return aw_BezEQ::createEffectInstance ((audioMasterCallback) cb); }
