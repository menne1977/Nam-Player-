#include "../audioeffectx.h"
namespace aw_Inflamer
{
#include "../../../ThirdParty/Airwindows/Inflamer/Inflamer.h"
#include "../../../ThirdParty/Airwindows/Inflamer/Inflamer.cpp"
#include "../../../ThirdParty/Airwindows/Inflamer/InflamerProc.cpp"
}
AudioEffect* aw_make_Inflamer (void* cb) { return aw_Inflamer::createEffectInstance ((audioMasterCallback) cb); }
