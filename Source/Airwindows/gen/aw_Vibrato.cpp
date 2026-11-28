#include "../audioeffectx.h"
namespace aw_Vibrato
{
#include "../../../ThirdParty/Airwindows/Vibrato/Vibrato.h"
#include "../../../ThirdParty/Airwindows/Vibrato/Vibrato.cpp"
#include "../../../ThirdParty/Airwindows/Vibrato/VibratoProc.cpp"
}
AudioEffect* aw_make_Vibrato (void* cb) { return aw_Vibrato::createEffectInstance ((audioMasterCallback) cb); }
