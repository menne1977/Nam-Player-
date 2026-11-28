#include "../audioeffectx.h"
namespace aw_Mojo
{
#include "../../../ThirdParty/Airwindows/Mojo/Mojo.h"
#include "../../../ThirdParty/Airwindows/Mojo/Mojo.cpp"
#include "../../../ThirdParty/Airwindows/Mojo/MojoProc.cpp"
}
AudioEffect* aw_make_Mojo (void* cb) { return aw_Mojo::createEffectInstance ((audioMasterCallback) cb); }
