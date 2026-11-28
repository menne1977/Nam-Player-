#include "../audioeffectx.h"
namespace aw_DustBunny
{
#include "../../../ThirdParty/Airwindows/DustBunny/DustBunny.h"
#include "../../../ThirdParty/Airwindows/DustBunny/DustBunny.cpp"
#include "../../../ThirdParty/Airwindows/DustBunny/DustBunnyProc.cpp"
}
AudioEffect* aw_make_DustBunny (void* cb) { return aw_DustBunny::createEffectInstance ((audioMasterCallback) cb); }
