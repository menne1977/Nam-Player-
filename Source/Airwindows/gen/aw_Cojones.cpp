#include "../audioeffectx.h"
namespace aw_Cojones
{
#include "../../../ThirdParty/Airwindows/Cojones/Cojones.h"
#include "../../../ThirdParty/Airwindows/Cojones/Cojones.cpp"
#include "../../../ThirdParty/Airwindows/Cojones/CojonesProc.cpp"
}
AudioEffect* aw_make_Cojones (void* cb) { return aw_Cojones::createEffectInstance ((audioMasterCallback) cb); }
