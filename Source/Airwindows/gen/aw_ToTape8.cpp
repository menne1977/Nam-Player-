#include "../audioeffectx.h"
namespace aw_ToTape8
{
#include "../../../ThirdParty/Airwindows/ToTape8/ToTape8.h"
#include "../../../ThirdParty/Airwindows/ToTape8/ToTape8.cpp"
#include "../../../ThirdParty/Airwindows/ToTape8/ToTape8Proc.cpp"
}
AudioEffect* aw_make_ToTape8 (void* cb) { return aw_ToTape8::createEffectInstance ((audioMasterCallback) cb); }
