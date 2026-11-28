#include "../audioeffectx.h"
namespace aw_ChorusEnsemble
{
#include "../../../ThirdParty/Airwindows/ChorusEnsemble/ChorusEnsemble.h"
#include "../../../ThirdParty/Airwindows/ChorusEnsemble/ChorusEnsemble.cpp"
#include "../../../ThirdParty/Airwindows/ChorusEnsemble/ChorusEnsembleProc.cpp"
}
AudioEffect* aw_make_ChorusEnsemble (void* cb) { return aw_ChorusEnsemble::createEffectInstance ((audioMasterCallback) cb); }
