#include "../audioeffectx.h"
namespace aw_ToTape5
{
#include "../../../ThirdParty/Airwindows/ToTape5/ToTape5.h"
#include "../../../ThirdParty/Airwindows/ToTape5/ToTape5.cpp"
#include "../../../ThirdParty/Airwindows/ToTape5/ToTape5Proc.cpp"
}
AudioEffect* aw_make_ToTape5 (void* cb) { return aw_ToTape5::createEffectInstance ((audioMasterCallback) cb); }
