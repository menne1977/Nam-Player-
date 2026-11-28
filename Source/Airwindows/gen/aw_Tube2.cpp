#include "../audioeffectx.h"
namespace aw_Tube2
{
#include "../../../ThirdParty/Airwindows/Tube2/Tube2.h"
#include "../../../ThirdParty/Airwindows/Tube2/Tube2.cpp"
#include "../../../ThirdParty/Airwindows/Tube2/Tube2Proc.cpp"
}
AudioEffect* aw_make_Tube2 (void* cb) { return aw_Tube2::createEffectInstance ((audioMasterCallback) cb); }
