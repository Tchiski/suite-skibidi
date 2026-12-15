#include "SplitEditor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new split::SplitProcessor(); }
