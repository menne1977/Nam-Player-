#include "../audioeffectx.h"
namespace aw_CrunchCoat
{
#include "../../../ThirdParty/Airwindows/CrunchCoat/CrunchCoat.h"
#include "../../../ThirdParty/Airwindows/CrunchCoat/CrunchCoat.cpp"
#include "../../../ThirdParty/Airwindows/CrunchCoat/CrunchCoatProc.cpp"
}
AudioEffect* aw_make_CrunchCoat (void* cb) { return aw_CrunchCoat::createEffectInstance ((audioMasterCallback) cb); }
