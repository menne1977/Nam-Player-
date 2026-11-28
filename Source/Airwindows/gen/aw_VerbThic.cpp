#include "../audioeffectx.h"
namespace aw_VerbThic
{
#include "../../../ThirdParty/Airwindows/VerbThic/VerbThic.h"
#include "../../../ThirdParty/Airwindows/VerbThic/VerbThic.cpp"
#include "../../../ThirdParty/Airwindows/VerbThic/VerbThicProc.cpp"
}
AudioEffect* aw_make_VerbThic (void* cb) { return aw_VerbThic::createEffectInstance ((audioMasterCallback) cb); }
