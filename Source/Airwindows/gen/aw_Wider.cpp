#include "../audioeffectx.h"
namespace aw_Wider
{
#include "../../../ThirdParty/Airwindows/Wider/Wider.h"
#include "../../../ThirdParty/Airwindows/Wider/Wider.cpp"
#include "../../../ThirdParty/Airwindows/Wider/WiderProc.cpp"
}
AudioEffect* aw_make_Wider (void* cb) { return aw_Wider::createEffectInstance ((audioMasterCallback) cb); }
