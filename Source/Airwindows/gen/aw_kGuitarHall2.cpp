#include "../audioeffectx.h"
namespace aw_kGuitarHall2
{
#include "../../../ThirdParty/Airwindows/kGuitarHall2/kGuitarHall2.h"
#include "../../../ThirdParty/Airwindows/kGuitarHall2/kGuitarHall2.cpp"
#include "../../../ThirdParty/Airwindows/kGuitarHall2/kGuitarHall2Proc.cpp"
}
AudioEffect* aw_make_kGuitarHall2 (void* cb) { return aw_kGuitarHall2::createEffectInstance ((audioMasterCallback) cb); }
