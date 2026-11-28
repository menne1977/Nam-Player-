#include "../audioeffectx.h"
namespace aw_Flutter
{
#include "../../../ThirdParty/Airwindows/Flutter/Flutter.h"
#include "../../../ThirdParty/Airwindows/Flutter/Flutter.cpp"
#include "../../../ThirdParty/Airwindows/Flutter/FlutterProc.cpp"
}
AudioEffect* aw_make_Flutter (void* cb) { return aw_Flutter::createEffectInstance ((audioMasterCallback) cb); }
