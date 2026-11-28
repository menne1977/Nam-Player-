#include "../audioeffectx.h"
namespace aw_ButterComp
{
#include "../../../ThirdParty/Airwindows/ButterComp/ButterComp.h"
#include "../../../ThirdParty/Airwindows/ButterComp/ButterComp.cpp"
#include "../../../ThirdParty/Airwindows/ButterComp/ButterCompProc.cpp"
}
AudioEffect* aw_make_ButterComp (void* cb) { return aw_ButterComp::createEffectInstance ((audioMasterCallback) cb); }
