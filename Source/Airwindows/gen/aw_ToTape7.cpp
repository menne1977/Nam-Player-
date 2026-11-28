#include "../audioeffectx.h"
namespace aw_ToTape7
{
#include "../../../ThirdParty/Airwindows/ToTape7/ToTape7.h"
#include "../../../ThirdParty/Airwindows/ToTape7/ToTape7.cpp"
#include "../../../ThirdParty/Airwindows/ToTape7/ToTape7Proc.cpp"
}
AudioEffect* aw_make_ToTape7 (void* cb) { return aw_ToTape7::createEffectInstance ((audioMasterCallback) cb); }
