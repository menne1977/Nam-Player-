#include "../audioeffectx.h"
namespace aw_SampleDelay
{
#include "../../../ThirdParty/Airwindows/SampleDelay/SampleDelay.h"
#include "../../../ThirdParty/Airwindows/SampleDelay/SampleDelay.cpp"
#include "../../../ThirdParty/Airwindows/SampleDelay/SampleDelayProc.cpp"
}
AudioEffect* aw_make_SampleDelay (void* cb) { return aw_SampleDelay::createEffectInstance ((audioMasterCallback) cb); }
