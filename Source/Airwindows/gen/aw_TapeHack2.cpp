#include "../audioeffectx.h"
namespace aw_TapeHack2
{
#include "../../../ThirdParty/Airwindows/TapeHack2/TapeHack2.h"
#include "../../../ThirdParty/Airwindows/TapeHack2/TapeHack2.cpp"
#include "../../../ThirdParty/Airwindows/TapeHack2/TapeHack2Proc.cpp"
}
AudioEffect* aw_make_TapeHack2 (void* cb) { return aw_TapeHack2::createEffectInstance ((audioMasterCallback) cb); }
