#include "../audioeffectx.h"
namespace aw_StoneFireComp
{
#include "../../../ThirdParty/Airwindows/StoneFireComp/StoneFireComp.h"
#include "../../../ThirdParty/Airwindows/StoneFireComp/StoneFireComp.cpp"
#include "../../../ThirdParty/Airwindows/StoneFireComp/StoneFireCompProc.cpp"
}
AudioEffect* aw_make_StoneFireComp (void* cb) { return aw_StoneFireComp::createEffectInstance ((audioMasterCallback) cb); }
