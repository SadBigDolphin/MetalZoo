#include "Processor.h"

namespace metalzoo
{
using namespace juce;
static AudioProcessorValueTreeState::ParameterLayout layout()
{
    AudioProcessorValueTreeState::ParameterLayout result;
    for (int i=0; i<Control::count; ++i)
    {
        const auto& d = definitions[i];
        ParameterID id{d.id,1};
        if (i == bypass)
            result.add(std::make_unique<AudioParameterBool>(id,d.name,d.initial > .5f));
        else if (i == oversampling)
            result.add(std::make_unique<AudioParameterChoice>(id,d.name,
                StringArray(qualities,3),(int)d.initial));
        else
        {
            NormalisableRange<float> range(d.min,d.max,d.step);
            if (i==midFreq)
                range=NormalisableRange<float>(d.min,d.max,
                    [](float a,float b,float n) { return a*std::pow(b/a,n); },
                    [](float a,float b,float hz) { return std::log(hz/a)/std::log(b/a); });
            auto attr=AudioParameterFloatAttributes().withLabel(d.unit)
                .withStringFromValueFunction([i](float v,int){ return String(v,i==midFreq ? 0 : 1); });
            result.add(std::make_unique<AudioParameterFloat>(id,d.name,range,d.initial,attr));
        }
    }
    return result;
}

Processor::Processor() : AudioProcessor(BusesProperties()
    .withInput("Input",AudioChannelSet::stereo(),true)
    .withOutput("Output",AudioChannelSet::stereo(),true)), state(*this,nullptr,"MetalZoo",layout())
{
    for (int i=0; i<Control::count; ++i)
        params[i] = state.getRawParameterValue(definitions[i].id);
}
Settings Processor::settings() const
{
    Settings s{};
    for (int i=0; i<Control::count; ++i)
    {
        const auto& d=definitions[i];
        const float v=params[i]->load(std::memory_order_relaxed);
        s[i]=std::isfinite(v) ? std::clamp(v,d.min,d.max) : d.initial;
    }
    return s;
}
bool Processor::isBusesLayoutSupported(const BusesLayout& b) const
{
    auto s = b.getMainOutputChannelSet();
    return s == b.getMainInputChannelSet() && (s == AudioChannelSet::mono() || s == AudioChannelSet::stereo());
}
void Processor::prepareToPlay(double sr,int n)
{
    engine.prepare((float)sr,n,settings());
    setLatencySamples(engine.latencySamples());
    activity.store(0);
}
void Processor::reset()
{
    engine.reset(settings());
    activity.store(0);
}
void Processor::processBlock(AudioBuffer<float>& audio,MidiBuffer&)
{
    ScopedNoDenormals guard;
    const auto s=settings();
    engine.process(audio,s);
    // Meter the pick attack before clipping and Level. The UI drains it at 30 Hz.
    const float peak=s[bypass]>.5f ? 0.f : engine.lastInputPeak();
    auto seen=activity.load(std::memory_order_relaxed);
    if (peak>seen && !activity.compare_exchange_strong(seen,peak,std::memory_order_relaxed))
        activity.store(peak,std::memory_order_relaxed);
}
void Processor::processBlockBypassed(AudioBuffer<float>& audio,MidiBuffer&)
{
    ScopedNoDenormals guard;
    auto s = settings();
    s[bypass]=1;
    activity.store(0);
    engine.process(audio,s);
}
void Processor::getStateInformation(MemoryBlock& data)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml,data);
}
void Processor::setStateInformation(const void* data,int size)
{
    if (auto xml = getXmlFromBinary(data,size); xml && xml->hasTagName(state.state.getType()))
    {
        auto restored = ValueTree::fromXml(*xml);
        for (const auto& d : definitions)
            if (!restored.getChildWithProperty("id",d.id).isValid())
                restored.appendChild(ValueTree("PARAM", {{"id",d.id},{"value",&d == &definitions[oversampling] ? 1.f : d.initial}}),nullptr);
        state.replaceState(restored);
    }
}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new metalzoo::Processor; }
