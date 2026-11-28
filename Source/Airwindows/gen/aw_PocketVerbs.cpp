#include "../audioeffectx.h"
namespace aw_PocketVerbs
{
#include "../../../ThirdParty/Airwindows/PocketVerbs/PocketVerbs.h"
#include "../../../ThirdParty/Airwindows/PocketVerbs/PocketVerbs.cpp"
#include "../../../ThirdParty/Airwindows/PocketVerbs/PocketVerbsProc.cpp"
}
AudioEffect* aw_make_PocketVerbs (void* cb) { return aw_PocketVerbs::createEffectInstance ((audioMasterCallback) cb); }
