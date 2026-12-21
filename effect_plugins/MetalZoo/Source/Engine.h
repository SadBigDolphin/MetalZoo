#pragma once
#include "Unleash.h"

namespace metalzoo
{
class Engine
{
    Diodes clip;
    Path paths[3];
    Delay dry;
    Channel channels[2];
    Tone tone;
    Eq eq;
    std::vector<Frame> frames;
    juce::SmoothedValue<float> controls[oversampling];
    int capacity=0, latency=0, warmup=0, prime=0, quality=0;
    float inputPeak=0;

    void select(int q)
    {
        if (q==quality) return;
        quality=q;
        warmup=0;
        auto& next=paths[q];
        if (next.weight.getCurrentValue()==0)
        {
            // Fill FIR and alignment buffers before admitting a cold path.
            auto* source=&paths[0];
            for (auto& path:paths)
                if (path.weight.getCurrentValue()>source->weight.getCurrentValue()) source=&path;
            next.reset();
            for (int i=0; i<2; ++i)
                next.circuit[i].envelope=source->circuit[i].envelope;
            warmup=prime;
        }
        for (auto& path:paths)
        {
            // Rebase all ramps if automation reverses a crossfade in flight.
            path.weight.setCurrentAndTargetValue(path.weight.getCurrentValue());
            path.weight.setTargetValue(&path==&next ? 1.f : 0.f);
        }
    }
public:
    int latencySamples() const { return latency; }
    float lastInputPeak() const { return inputPeak; }
    double tailSeconds() const { return 2.5; }

    void prepare(float rate,int size,const Settings& s)
    {
        capacity=juce::jlimit(64,4096,size);
        frames.resize(capacity);
        clip.prepare();
        latency=0;
        for (int i=0; i<3; ++i)
        {
            paths[i].prepare(i ? i+1 : 0,rate,capacity);
            latency=std::max(latency,paths[i].delay);
        }
        for (auto& p:paths) p.pad.prepare(latency-p.delay);
        dry.prepare(latency);
        prime=2*latency+(int)(.012f*rate);
        tone.prepare(rate);
        for (auto& ch:channels) ch.prepare(rate);
        for (auto& v:controls) v.reset(rate,.016);
        controls[bypass].reset(rate,.006);
        reset(s);
    }

    void reset(const Settings& s)
    {
        for (auto& ch:channels) ch.reset();
        dry.reset();
        inputPeak=0;
        quality=juce::roundToInt(s[oversampling]);
        warmup=0;
        for (int i=0; i<3; ++i)
        {
            paths[i].reset();
            paths[i].weight.setCurrentAndTargetValue(i==quality ? 1.f : 0.f);
        }
        for (int i=0; i<oversampling; ++i) controls[i].setCurrentAndTargetValue(s[i]);
        eq.set(tone,s);
    }

    void process(juce::AudioBuffer<float>& audio,const Settings& s)
    {
        inputPeak=0;
        if (!capacity || !audio.getNumChannels() || audio.getNumChannels()>2) return;
        for (int i=0; i<oversampling; ++i) controls[i].setTargetValue(s[i]);
        select(juce::roundToInt(s[oversampling]));
        for (int i=0; i<audio.getNumSamples(); i+=capacity)
            chunk(Block(audio).getSubBlock(i,std::min(capacity,audio.getNumSamples()-i)));
    }

private:
    void chunk(Block audio)
    {
        const auto n=audio.getNumSamples();
        for (size_t i=0; i<n; ++i)
        {
            for (size_t ch=0; ch<audio.getNumChannels(); ++ch)
            {
                auto& x=audio.getChannelPointer(ch)[i];
                if (!std::isfinite(x) || std::abs(x)>1.e12f) x=0;
                inputPeak=std::max(inputPeak,std::abs(x));
            }
            const float d=.01f*controls[dist].getNextValue();
            frames[i]={2+250*d*d*d,.01f*controls[war].getNextValue()};
        }
        for (auto& p:paths)
            if (p.weight.getTargetValue()>0 || p.weight.getCurrentValue()>0)
                p.render(audio,frames.data(),clip);
        dry.process(audio);
        for (size_t i=0; i<n; ++i)
        {
            float sum[2]{};
            for (auto& p:paths)
            {
                const float w=warmup ? p.weight.getCurrentValue() : p.weight.getNextValue();
                if (w>0)
                    for (size_t ch=0; ch<audio.getNumChannels(); ++ch)
                        sum[ch]+=w*p.output.getReadPointer((int)ch)[i];
            }
            if (warmup) --warmup;
            Settings f{};
            const float gain=.01f*controls[level].getNextValue();
            f[level]=2.5f*gain*gain;
            for (int k:{frost,swarm,necro,feedback,bunker}) f[k]=.01f*controls[k].getNextValue();
            if (controls[high].isSmoothing() || controls[low].isSmoothing()
                || controls[middle].isSmoothing() || controls[midFreq].isSmoothing())
            {
                for (int k:{high,low,middle,midFreq}) f[k]=controls[k].getNextValue();
                eq.set(tone,f);
            }
            const float dryMix=controls[bypass].getNextValue();
            for (size_t ch=0; ch<audio.getNumChannels(); ++ch)
            {
                auto& x=audio.getChannelPointer(ch)[i];
                const float y=channels[ch].tick(sum[ch],f,tone,eq);
                x=dryMix*x+(1-dryMix)*y;
            }
        }
    }
};
}
