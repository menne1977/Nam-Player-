#include "../audioeffectx.h"
namespace aw_NonlinearSpace
{
#include "../../../ThirdParty/Airwindows/NonlinearSpace/NonlinearSpace.h"
#include "../../../ThirdParty/Airwindows/NonlinearSpace/NonlinearSpace.cpp"
#include "../../../ThirdParty/Airwindows/NonlinearSpace/NonlinearSpaceProc.cpp"
}
AudioEffect* aw_make_NonlinearSpace (void* cb) { return aw_NonlinearSpace::createEffectInstance ((audioMasterCallback) cb); }
