#include "../audioeffectx.h"
namespace aw_PurestEcho
{
#include "../../../ThirdParty/Airwindows/PurestEcho/PurestEcho.h"
#include "../../../ThirdParty/Airwindows/PurestEcho/PurestEcho.cpp"
#include "../../../ThirdParty/Airwindows/PurestEcho/PurestEchoProc.cpp"
}
AudioEffect* aw_make_PurestEcho (void* cb) { return aw_PurestEcho::createEffectInstance ((audioMasterCallback) cb); }
