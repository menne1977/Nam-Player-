#include "../audioeffectx.h"
namespace aw_kStation
{
#include "../../../ThirdParty/Airwindows/kStation/kStation.h"
#include "../../../ThirdParty/Airwindows/kStation/kStation.cpp"
#include "../../../ThirdParty/Airwindows/kStation/kStationProc.cpp"
}
AudioEffect* aw_make_kStation (void* cb) { return aw_kStation::createEffectInstance ((audioMasterCallback) cb); }
