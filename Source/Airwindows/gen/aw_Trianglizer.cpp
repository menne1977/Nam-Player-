#include "../audioeffectx.h"
namespace aw_Trianglizer
{
#include "../../../ThirdParty/Airwindows/Trianglizer/Trianglizer.h"
#include "../../../ThirdParty/Airwindows/Trianglizer/Trianglizer.cpp"
#include "../../../ThirdParty/Airwindows/Trianglizer/TrianglizerProc.cpp"
}
AudioEffect* aw_make_Trianglizer (void* cb) { return aw_Trianglizer::createEffectInstance ((audioMasterCallback) cb); }
