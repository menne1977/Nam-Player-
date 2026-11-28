#include "../audioeffectx.h"
namespace aw_SurgeTide
{
#include "../../../ThirdParty/Airwindows/SurgeTide/SurgeTide.h"
#include "../../../ThirdParty/Airwindows/SurgeTide/SurgeTide.cpp"
#include "../../../ThirdParty/Airwindows/SurgeTide/SurgeTideProc.cpp"
}
AudioEffect* aw_make_SurgeTide (void* cb) { return aw_SurgeTide::createEffectInstance ((audioMasterCallback) cb); }
