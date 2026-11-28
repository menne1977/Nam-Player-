#include "../audioeffectx.h"
namespace aw_AngleEQ
{
#include "../../../ThirdParty/Airwindows/AngleEQ/AngleEQ.h"
#include "../../../ThirdParty/Airwindows/AngleEQ/AngleEQ.cpp"
#include "../../../ThirdParty/Airwindows/AngleEQ/AngleEQProc.cpp"
}
AudioEffect* aw_make_AngleEQ (void* cb) { return aw_AngleEQ::createEffectInstance ((audioMasterCallback) cb); }
