#include "../audioeffectx.h"
namespace aw_AutoPan
{
#include "../../../ThirdParty/Airwindows/AutoPan/AutoPan.h"
#include "../../../ThirdParty/Airwindows/AutoPan/AutoPan.cpp"
#include "../../../ThirdParty/Airwindows/AutoPan/AutoPanProc.cpp"
}
AudioEffect* aw_make_AutoPan (void* cb) { return aw_AutoPan::createEffectInstance ((audioMasterCallback) cb); }
