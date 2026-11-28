#include "../audioeffectx.h"
namespace aw_kCyberCity
{
#include "../../../ThirdParty/Airwindows/kCyberCity/kCyberCity.h"
#include "../../../ThirdParty/Airwindows/kCyberCity/kCyberCity.cpp"
#include "../../../ThirdParty/Airwindows/kCyberCity/kCyberCityProc.cpp"
}
AudioEffect* aw_make_kCyberCity (void* cb) { return aw_kCyberCity::createEffectInstance ((audioMasterCallback) cb); }
