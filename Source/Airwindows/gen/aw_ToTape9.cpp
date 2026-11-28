#include "../audioeffectx.h"
namespace aw_ToTape9
{
#include "../../../ThirdParty/Airwindows/ToTape9/ToTape9.h"
#include "../../../ThirdParty/Airwindows/ToTape9/ToTape9.cpp"
#include "../../../ThirdParty/Airwindows/ToTape9/ToTape9Proc.cpp"
}
AudioEffect* aw_make_ToTape9 (void* cb) { return aw_ToTape9::createEffectInstance ((audioMasterCallback) cb); }
