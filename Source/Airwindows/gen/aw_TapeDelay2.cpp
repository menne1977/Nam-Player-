#include "../audioeffectx.h"
namespace aw_TapeDelay2
{
#include "../../../ThirdParty/Airwindows/TapeDelay2/TapeDelay2.h"
#include "../../../ThirdParty/Airwindows/TapeDelay2/TapeDelay2.cpp"
#include "../../../ThirdParty/Airwindows/TapeDelay2/TapeDelay2Proc.cpp"
}
AudioEffect* aw_make_TapeDelay2 (void* cb) { return aw_TapeDelay2::createEffectInstance ((audioMasterCallback) cb); }
