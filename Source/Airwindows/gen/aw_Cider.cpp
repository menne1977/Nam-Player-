#include "../audioeffectx.h"
namespace aw_Cider
{
#include "../../../ThirdParty/Airwindows/Cider/Cider.h"
#include "../../../ThirdParty/Airwindows/Cider/Cider.cpp"
#include "../../../ThirdParty/Airwindows/Cider/CiderProc.cpp"
}
AudioEffect* aw_make_Cider (void* cb) { return aw_Cider::createEffectInstance ((audioMasterCallback) cb); }
