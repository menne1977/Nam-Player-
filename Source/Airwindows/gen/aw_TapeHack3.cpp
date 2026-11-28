#include "../audioeffectx.h"
namespace aw_TapeHack3
{
#include "../../../ThirdParty/Airwindows/TapeHack3/TapeHack3.h"
#include "../../../ThirdParty/Airwindows/TapeHack3/TapeHack3.cpp"
#include "../../../ThirdParty/Airwindows/TapeHack3/TapeHack3Proc.cpp"
}
AudioEffect* aw_make_TapeHack3 (void* cb) { return aw_TapeHack3::createEffectInstance ((audioMasterCallback) cb); }
