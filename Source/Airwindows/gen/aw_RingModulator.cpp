#include "../audioeffectx.h"
namespace aw_RingModulator
{
#include "../../../ThirdParty/Airwindows/RingModulator/RingModulator.h"
#include "../../../ThirdParty/Airwindows/RingModulator/RingModulator.cpp"
#include "../../../ThirdParty/Airwindows/RingModulator/RingModulatorProc.cpp"
}
AudioEffect* aw_make_RingModulator (void* cb) { return aw_RingModulator::createEffectInstance ((audioMasterCallback) cb); }
