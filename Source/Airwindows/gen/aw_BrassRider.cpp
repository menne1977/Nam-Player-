#include "../audioeffectx.h"
namespace aw_BrassRider
{
#include "../../../ThirdParty/Airwindows/BrassRider/BrassRider.h"
#include "../../../ThirdParty/Airwindows/BrassRider/BrassRider.cpp"
#include "../../../ThirdParty/Airwindows/BrassRider/BrassRiderProc.cpp"
}
AudioEffect* aw_make_BrassRider (void* cb) { return aw_BrassRider::createEffectInstance ((audioMasterCallback) cb); }
