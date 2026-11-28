#include "../audioeffectx.h"
namespace aw_Hull
{
#include "../../../ThirdParty/Airwindows/Hull/Hull.h"
#include "../../../ThirdParty/Airwindows/Hull/Hull.cpp"
#include "../../../ThirdParty/Airwindows/Hull/HullProc.cpp"
}
AudioEffect* aw_make_Hull (void* cb) { return aw_Hull::createEffectInstance ((audioMasterCallback) cb); }
