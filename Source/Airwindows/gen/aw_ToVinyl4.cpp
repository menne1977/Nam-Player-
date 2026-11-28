#include "../audioeffectx.h"
namespace aw_ToVinyl4
{
#include "../../../ThirdParty/Airwindows/ToVinyl4/ToVinyl4.h"
#include "../../../ThirdParty/Airwindows/ToVinyl4/ToVinyl4.cpp"
#include "../../../ThirdParty/Airwindows/ToVinyl4/ToVinyl4Proc.cpp"
}
AudioEffect* aw_make_ToVinyl4 (void* cb) { return aw_ToVinyl4::createEffectInstance ((audioMasterCallback) cb); }
