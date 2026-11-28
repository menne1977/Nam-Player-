#include "../audioeffectx.h"
namespace aw_kRockstar
{
#include "../../../ThirdParty/Airwindows/kRockstar/kRockstar.h"
#include "../../../ThirdParty/Airwindows/kRockstar/kRockstar.cpp"
#include "../../../ThirdParty/Airwindows/kRockstar/kRockstarProc.cpp"
}
AudioEffect* aw_make_kRockstar (void* cb) { return aw_kRockstar::createEffectInstance ((audioMasterCallback) cb); }
