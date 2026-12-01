// Tchiskibidi Experimental: a STYLE plugin (all the code lives in Shared/TchiskibidiStyle*.h)
#include "TchiskibidiStyleEditor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new tstyle::StyleProcessor (tstyle::StyleId::Experimental); }
