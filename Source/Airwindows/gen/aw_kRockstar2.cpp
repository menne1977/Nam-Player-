#include "../audioeffectx.h"
namespace aw_kRockstar2
{
#include "../../../ThirdParty/Airwindows/kRockstar2/kRockstar2.h"
#include "../../../ThirdParty/Airwindows/kRockstar2/kRockstar2.cpp"
#include "../../../ThirdParty/Airwindows/kRockstar2/kRockstar2Proc.cpp"
}
AudioEffect* aw_make_kRockstar2 (void* cb) { return aw_kRockstar2::createEffectInstance ((audioMasterCallback) cb); }
