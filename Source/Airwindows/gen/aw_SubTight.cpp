#include "../audioeffectx.h"
namespace aw_SubTight
{
#include "../../../ThirdParty/Airwindows/SubTight/SubTight.h"
#include "../../../ThirdParty/Airwindows/SubTight/SubTight.cpp"
#include "../../../ThirdParty/Airwindows/SubTight/SubTightProc.cpp"
}
AudioEffect* aw_make_SubTight (void* cb) { return aw_SubTight::createEffectInstance ((audioMasterCallback) cb); }
