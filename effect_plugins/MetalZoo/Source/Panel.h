#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"

namespace metalzoo
{
inline constexpr int panelWidth=560, panelHeight=820, extensionWidth=300;
using Bindings=std::array<juce::RangedAudioParameter*,count>;
std::unique_ptr<juce::Component> makePanel(Bindings,std::atomic<float>& activity, std::function<void(bool)> expand);
}
