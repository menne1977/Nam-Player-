#include "../audioeffectx.h"
namespace aw_ToneSlant
{
#include "../../../ThirdParty/Airwindows/ToneSlant/ToneSlant.h"
#include "../../../ThirdParty/Airwindows/ToneSlant/ToneSlant.cpp"
#include "../../../ThirdParty/Airwindows/ToneSlant/ToneSlantProc.cpp"
}
AudioEffect* aw_make_ToneSlant (void* cb) { return aw_ToneSlant::createEffectInstance ((audioMasterCallback) cb); }
