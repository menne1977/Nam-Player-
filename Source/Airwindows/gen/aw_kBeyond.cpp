#include "../audioeffectx.h"
namespace aw_kBeyond
{
#include "../../../ThirdParty/Airwindows/kBeyond/kBeyond.h"
#include "../../../ThirdParty/Airwindows/kBeyond/kBeyond.cpp"
#include "../../../ThirdParty/Airwindows/kBeyond/kBeyondProc.cpp"
}
AudioEffect* aw_make_kBeyond (void* cb) { return aw_kBeyond::createEffectInstance ((audioMasterCallback) cb); }
