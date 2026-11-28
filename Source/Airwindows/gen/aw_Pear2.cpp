#include "../audioeffectx.h"
namespace aw_Pear2
{
#include "../../../ThirdParty/Airwindows/Pear2/Pear2.h"
#include "../../../ThirdParty/Airwindows/Pear2/Pear2.cpp"
#include "../../../ThirdParty/Airwindows/Pear2/Pear2Proc.cpp"
}
AudioEffect* aw_make_Pear2 (void* cb) { return aw_Pear2::createEffectInstance ((audioMasterCallback) cb); }
