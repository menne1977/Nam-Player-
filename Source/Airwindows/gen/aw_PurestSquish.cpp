#include "../audioeffectx.h"
namespace aw_PurestSquish
{
#include "../../../ThirdParty/Airwindows/PurestSquish/PurestSquish.h"
#include "../../../ThirdParty/Airwindows/PurestSquish/PurestSquish.cpp"
#include "../../../ThirdParty/Airwindows/PurestSquish/PurestSquishProc.cpp"
}
AudioEffect* aw_make_PurestSquish (void* cb) { return aw_PurestSquish::createEffectInstance ((audioMasterCallback) cb); }
