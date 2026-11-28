#include "../audioeffectx.h"
namespace aw_Dark
{
#include "../../../ThirdParty/Airwindows/Dark/Dark.h"
#include "../../../ThirdParty/Airwindows/Dark/Dark.cpp"
#include "../../../ThirdParty/Airwindows/Dark/DarkProc.cpp"
}
AudioEffect* aw_make_Dark (void* cb) { return aw_Dark::createEffectInstance ((audioMasterCallback) cb); }
