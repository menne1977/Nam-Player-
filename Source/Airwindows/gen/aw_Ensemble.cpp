#include "../audioeffectx.h"
namespace aw_Ensemble
{
#include "../../../ThirdParty/Airwindows/Ensemble/Ensemble.h"
#include "../../../ThirdParty/Airwindows/Ensemble/Ensemble.cpp"
#include "../../../ThirdParty/Airwindows/Ensemble/EnsembleProc.cpp"
}
AudioEffect* aw_make_Ensemble (void* cb) { return aw_Ensemble::createEffectInstance ((audioMasterCallback) cb); }
