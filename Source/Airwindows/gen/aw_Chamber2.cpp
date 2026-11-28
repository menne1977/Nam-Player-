#include "../audioeffectx.h"
namespace aw_Chamber2
{
#include "../../../ThirdParty/Airwindows/Chamber2/Chamber2.h"
#include "../../../ThirdParty/Airwindows/Chamber2/Chamber2.cpp"
#include "../../../ThirdParty/Airwindows/Chamber2/Chamber2Proc.cpp"
}
AudioEffect* aw_make_Chamber2 (void* cb) { return aw_Chamber2::createEffectInstance ((audioMasterCallback) cb); }
