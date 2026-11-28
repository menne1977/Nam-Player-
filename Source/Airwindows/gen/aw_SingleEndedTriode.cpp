#include "../audioeffectx.h"
namespace aw_SingleEndedTriode
{
#include "../../../ThirdParty/Airwindows/SingleEndedTriode/SingleEndedTriode.h"
#include "../../../ThirdParty/Airwindows/SingleEndedTriode/SingleEndedTriode.cpp"
#include "../../../ThirdParty/Airwindows/SingleEndedTriode/SingleEndedTriodeProc.cpp"
}
AudioEffect* aw_make_SingleEndedTriode (void* cb) { return aw_SingleEndedTriode::createEffectInstance ((audioMasterCallback) cb); }
