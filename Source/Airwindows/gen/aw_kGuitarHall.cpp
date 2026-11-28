#include "../audioeffectx.h"
namespace aw_kGuitarHall
{
#include "../../../ThirdParty/Airwindows/kGuitarHall/kGuitarHall.h"
#include "../../../ThirdParty/Airwindows/kGuitarHall/kGuitarHall.cpp"
#include "../../../ThirdParty/Airwindows/kGuitarHall/kGuitarHallProc.cpp"
}
AudioEffect* aw_make_kGuitarHall (void* cb) { return aw_kGuitarHall::createEffectInstance ((audioMasterCallback) cb); }
