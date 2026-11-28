#include "../audioeffectx.h"
namespace aw_Zoom
{
#include "../../../ThirdParty/Airwindows/Zoom/Zoom.h"
#include "../../../ThirdParty/Airwindows/Zoom/Zoom.cpp"
#include "../../../ThirdParty/Airwindows/Zoom/ZoomProc.cpp"
}
AudioEffect* aw_make_Zoom (void* cb) { return aw_Zoom::createEffectInstance ((audioMasterCallback) cb); }
