#include "BrrrEditor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new brrr::BrrrProcessor(); }
