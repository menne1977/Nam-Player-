#include "../audioeffectx.h"
namespace aw_DeRez3
{
#include "../../../ThirdParty/Airwindows/DeRez3/DeRez3.h"
#include "../../../ThirdParty/Airwindows/DeRez3/DeRez3.cpp"
#include "../../../ThirdParty/Airwindows/DeRez3/DeRez3Proc.cpp"
}
AudioEffect* aw_make_DeRez3 (void* cb) { return aw_DeRez3::createEffectInstance ((audioMasterCallback) cb); }
