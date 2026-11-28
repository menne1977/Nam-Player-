#include "../audioeffectx.h"
namespace aw_Crystal
{
#include "../../../ThirdParty/Airwindows/Crystal/Crystal.h"
#include "../../../ThirdParty/Airwindows/Crystal/Crystal.cpp"
#include "../../../ThirdParty/Airwindows/Crystal/CrystalProc.cpp"
}
AudioEffect* aw_make_Crystal (void* cb) { return aw_Crystal::createEffectInstance ((audioMasterCallback) cb); }
