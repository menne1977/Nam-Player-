#include "../audioeffectx.h"
namespace aw_Disintegrate
{
#include "../../../ThirdParty/Airwindows/Disintegrate/Disintegrate.h"
#include "../../../ThirdParty/Airwindows/Disintegrate/Disintegrate.cpp"
#include "../../../ThirdParty/Airwindows/Disintegrate/DisintegrateProc.cpp"
}
AudioEffect* aw_make_Disintegrate (void* cb) { return aw_Disintegrate::createEffectInstance ((audioMasterCallback) cb); }
