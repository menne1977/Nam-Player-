#include "../audioeffectx.h"
namespace aw_Texturize
{
#include "../../../ThirdParty/Airwindows/Texturize/Texturize.h"
#include "../../../ThirdParty/Airwindows/Texturize/Texturize.cpp"
#include "../../../ThirdParty/Airwindows/Texturize/TexturizeProc.cpp"
}
AudioEffect* aw_make_Texturize (void* cb) { return aw_Texturize::createEffectInstance ((audioMasterCallback) cb); }
