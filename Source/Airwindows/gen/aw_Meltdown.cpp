#include "../audioeffectx.h"
namespace aw_Meltdown
{
#include "../../../ThirdParty/Airwindows/Meltdown/Meltdown.h"
#include "../../../ThirdParty/Airwindows/Meltdown/Meltdown.cpp"
#include "../../../ThirdParty/Airwindows/Meltdown/MeltdownProc.cpp"
}
AudioEffect* aw_make_Meltdown (void* cb) { return aw_Meltdown::createEffectInstance ((audioMasterCallback) cb); }
