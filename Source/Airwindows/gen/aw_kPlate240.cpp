#include "../audioeffectx.h"
namespace aw_kPlate240
{
#include "../../../ThirdParty/Airwindows/kPlate240/kPlate240.h"
#include "../../../ThirdParty/Airwindows/kPlate240/kPlate240.cpp"
#include "../../../ThirdParty/Airwindows/kPlate240/kPlate240Proc.cpp"
}
AudioEffect* aw_make_kPlate240 (void* cb) { return aw_kPlate240::createEffectInstance ((audioMasterCallback) cb); }
