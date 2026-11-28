#include "../audioeffectx.h"
namespace aw_MatrixVerb
{
#include "../../../ThirdParty/Airwindows/MatrixVerb/MatrixVerb.h"
#include "../../../ThirdParty/Airwindows/MatrixVerb/MatrixVerb.cpp"
#include "../../../ThirdParty/Airwindows/MatrixVerb/MatrixVerbProc.cpp"
}
AudioEffect* aw_make_MatrixVerb (void* cb) { return aw_MatrixVerb::createEffectInstance ((audioMasterCallback) cb); }
