#include "../audioeffectx.h"
namespace aw_Podcast
{
#include "../../../ThirdParty/Airwindows/Podcast/Podcast.h"
#include "../../../ThirdParty/Airwindows/Podcast/Podcast.cpp"
#include "../../../ThirdParty/Airwindows/Podcast/PodcastProc.cpp"
}
AudioEffect* aw_make_Podcast (void* cb) { return aw_Podcast::createEffectInstance ((audioMasterCallback) cb); }
