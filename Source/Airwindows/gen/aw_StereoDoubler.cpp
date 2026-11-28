#include "../audioeffectx.h"
namespace aw_StereoDoubler
{
#include "../../../ThirdParty/Airwindows/StereoDoubler/StereoDoubler.h"
#include "../../../ThirdParty/Airwindows/StereoDoubler/StereoDoubler.cpp"
#include "../../../ThirdParty/Airwindows/StereoDoubler/StereoDoublerProc.cpp"
}
AudioEffect* aw_make_StereoDoubler (void* cb) { return aw_StereoDoubler::createEffectInstance ((audioMasterCallback) cb); }
