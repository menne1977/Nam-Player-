#include "../audioeffectx.h"
namespace aw_ButterComp2
{
#include "../../../ThirdParty/Airwindows/ButterComp2/ButterComp2.h"
#include "../../../ThirdParty/Airwindows/ButterComp2/ButterComp2.cpp"
#include "../../../ThirdParty/Airwindows/ButterComp2/ButterComp2Proc.cpp"
}
AudioEffect* aw_make_ButterComp2 (void* cb) { return aw_ButterComp2::createEffectInstance ((audioMasterCallback) cb); }
