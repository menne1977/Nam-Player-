#include "../audioeffectx.h"
namespace aw_kPlate140
{
#include "../../../ThirdParty/Airwindows/kPlate140/kPlate140.h"
#include "../../../ThirdParty/Airwindows/kPlate140/kPlate140.cpp"
#include "../../../ThirdParty/Airwindows/kPlate140/kPlate140Proc.cpp"
}
AudioEffect* aw_make_kPlate140 (void* cb) { return aw_kPlate140::createEffectInstance ((audioMasterCallback) cb); }
