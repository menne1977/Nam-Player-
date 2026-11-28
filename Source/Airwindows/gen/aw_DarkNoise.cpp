#include "../audioeffectx.h"
namespace aw_DarkNoise
{
#include "../../../ThirdParty/Airwindows/DarkNoise/DarkNoise.h"
#include "../../../ThirdParty/Airwindows/DarkNoise/DarkNoise.cpp"
#include "../../../ThirdParty/Airwindows/DarkNoise/DarkNoiseProc.cpp"
}
AudioEffect* aw_make_DarkNoise (void* cb) { return aw_DarkNoise::createEffectInstance ((audioMasterCallback) cb); }
