#include "../audioeffectx.h"
namespace aw_Point
{
#include "../../../ThirdParty/Airwindows/Point/Point.h"
#include "../../../ThirdParty/Airwindows/Point/Point.cpp"
#include "../../../ThirdParty/Airwindows/Point/PointProc.cpp"
}
AudioEffect* aw_make_Point (void* cb) { return aw_Point::createEffectInstance ((audioMasterCallback) cb); }
