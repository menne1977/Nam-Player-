#include "../audioeffectx.h"
namespace aw_StudioTan
{
#include "../../../ThirdParty/Airwindows/StudioTan/StudioTan.h"
#include "../../../ThirdParty/Airwindows/StudioTan/StudioTan.cpp"
#include "../../../ThirdParty/Airwindows/StudioTan/StudioTanProc.cpp"
}
AudioEffect* aw_make_StudioTan (void* cb) { return aw_StudioTan::createEffectInstance ((audioMasterCallback) cb); }
