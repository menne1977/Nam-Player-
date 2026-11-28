#include "../audioeffectx.h"
namespace aw_Edge
{
#include "../../../ThirdParty/Airwindows/Edge/Edge.h"
#include "../../../ThirdParty/Airwindows/Edge/Edge.cpp"
#include "../../../ThirdParty/Airwindows/Edge/EdgeProc.cpp"
}
AudioEffect* aw_make_Edge (void* cb) { return aw_Edge::createEffectInstance ((audioMasterCallback) cb); }
