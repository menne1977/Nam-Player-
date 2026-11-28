#include "../audioeffectx.h"
namespace aw_kCosmos
{
#include "../../../ThirdParty/Airwindows/kCosmos/kCosmos.h"
#include "../../../ThirdParty/Airwindows/kCosmos/kCosmos.cpp"
#include "../../../ThirdParty/Airwindows/kCosmos/kCosmosProc.cpp"
}
AudioEffect* aw_make_kCosmos (void* cb) { return aw_kCosmos::createEffectInstance ((audioMasterCallback) cb); }
