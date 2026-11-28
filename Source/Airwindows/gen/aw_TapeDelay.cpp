#include "../audioeffectx.h"
namespace aw_TapeDelay
{
#include "../../../ThirdParty/Airwindows/TapeDelay/TapeDelay.h"
#include "../../../ThirdParty/Airwindows/TapeDelay/TapeDelay.cpp"
#include "../../../ThirdParty/Airwindows/TapeDelay/TapeDelayProc.cpp"
}
AudioEffect* aw_make_TapeDelay (void* cb) { return aw_TapeDelay::createEffectInstance ((audioMasterCallback) cb); }
