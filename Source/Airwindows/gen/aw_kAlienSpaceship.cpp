#include "../audioeffectx.h"
namespace aw_kAlienSpaceship
{
#include "../../../ThirdParty/Airwindows/kAlienSpaceship/kAlienSpaceship.h"
#include "../../../ThirdParty/Airwindows/kAlienSpaceship/kAlienSpaceship.cpp"
#include "../../../ThirdParty/Airwindows/kAlienSpaceship/kAlienSpaceshipProc.cpp"
}
AudioEffect* aw_make_kAlienSpaceship (void* cb) { return aw_kAlienSpaceship::createEffectInstance ((audioMasterCallback) cb); }
