#include "../audioeffectx.h"
namespace aw_Melt
{
#include "../../../ThirdParty/Airwindows/Melt/Melt.h"
#include "../../../ThirdParty/Airwindows/Melt/Melt.cpp"
#include "../../../ThirdParty/Airwindows/Melt/MeltProc.cpp"
}
AudioEffect* aw_make_Melt (void* cb) { return aw_Melt::createEffectInstance ((audioMasterCallback) cb); }
