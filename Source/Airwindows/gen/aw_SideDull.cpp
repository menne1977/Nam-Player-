#include "../audioeffectx.h"
namespace aw_SideDull
{
#include "../../../ThirdParty/Airwindows/SideDull/SideDull.h"
#include "../../../ThirdParty/Airwindows/SideDull/SideDull.cpp"
#include "../../../ThirdParty/Airwindows/SideDull/SideDullProc.cpp"
}
AudioEffect* aw_make_SideDull (void* cb) { return aw_SideDull::createEffectInstance ((audioMasterCallback) cb); }
