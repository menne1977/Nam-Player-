#include "../audioeffectx.h"
namespace aw_BeziComp
{
#include "../../../ThirdParty/Airwindows/BeziComp/BeziComp.h"
#include "../../../ThirdParty/Airwindows/BeziComp/BeziComp.cpp"
#include "../../../ThirdParty/Airwindows/BeziComp/BeziCompProc.cpp"
}
AudioEffect* aw_make_BeziComp (void* cb) { return aw_BeziComp::createEffectInstance ((audioMasterCallback) cb); }
