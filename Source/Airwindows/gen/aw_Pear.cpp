#include "../audioeffectx.h"
namespace aw_Pear
{
#include "../../../ThirdParty/Airwindows/Pear/Pear.h"
#include "../../../ThirdParty/Airwindows/Pear/Pear.cpp"
#include "../../../ThirdParty/Airwindows/Pear/PearProc.cpp"
}
AudioEffect* aw_make_Pear (void* cb) { return aw_Pear::createEffectInstance ((audioMasterCallback) cb); }
