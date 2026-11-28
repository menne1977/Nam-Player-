#include "../audioeffectx.h"
namespace aw_ToTape6
{
#include "../../../ThirdParty/Airwindows/ToTape6/ToTape6.h"
#include "../../../ThirdParty/Airwindows/ToTape6/ToTape6.cpp"
#include "../../../ThirdParty/Airwindows/ToTape6/ToTape6Proc.cpp"
}
AudioEffect* aw_make_ToTape6 (void* cb) { return aw_ToTape6::createEffectInstance ((audioMasterCallback) cb); }
