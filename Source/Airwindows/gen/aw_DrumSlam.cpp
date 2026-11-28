#include "../audioeffectx.h"
namespace aw_DrumSlam
{
#include "../../../ThirdParty/Airwindows/DrumSlam/DrumSlam.h"
#include "../../../ThirdParty/Airwindows/DrumSlam/DrumSlam.cpp"
#include "../../../ThirdParty/Airwindows/DrumSlam/DrumSlamProc.cpp"
}
AudioEffect* aw_make_DrumSlam (void* cb) { return aw_DrumSlam::createEffectInstance ((audioMasterCallback) cb); }
