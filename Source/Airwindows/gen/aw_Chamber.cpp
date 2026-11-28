#include "../audioeffectx.h"
namespace aw_Chamber
{
#include "../../../ThirdParty/Airwindows/Chamber/Chamber.h"
#include "../../../ThirdParty/Airwindows/Chamber/Chamber.cpp"
#include "../../../ThirdParty/Airwindows/Chamber/ChamberProc.cpp"
}
AudioEffect* aw_make_Chamber (void* cb) { return aw_Chamber::createEffectInstance ((audioMasterCallback) cb); }
