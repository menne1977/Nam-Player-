#include "../audioeffectx.h"
namespace aw_TapeHack
{
#include "../../../ThirdParty/Airwindows/TapeHack/TapeHack.h"
#include "../../../ThirdParty/Airwindows/TapeHack/TapeHack.cpp"
#include "../../../ThirdParty/Airwindows/TapeHack/TapeHackProc.cpp"
}
AudioEffect* aw_make_TapeHack (void* cb) { return aw_TapeHack::createEffectInstance ((audioMasterCallback) cb); }
