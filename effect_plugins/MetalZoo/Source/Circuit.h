#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"

namespace metalzoo
{
using Block=juce::dsp::AudioBlock<float>;

// Invert the static shunt law once, outside the audio callback. The voltage
// demand x is split between the linear shunt path and antiparallel diodes:
// x = v + 2 R Is sinh(v / nVt). Odd symmetry lets us store just one half.
struct Diodes
{
    std::array<float,8193> volts{};
    void prepare()
    {
        for (size_t i=1; i<volts.size(); ++i)
        {
            double lo=0, hi=1;
            for (int j=0; j<26; ++j)
            {
                const double v=(lo+hi)*.5;
                if (v + .000002*std::sinh(v/.044) < i/256.0) lo=v;
                else hi=v;
            }
            volts[i]=(float)lo;
        }
    }
    float operator()(float x) const
    {
        const float t=std::min(8191.f,std::abs(x)*256);
        const int i=(int)t;
        return std::copysign(volts[i]+(t-i)*(volts[i+1]-volts[i]),x);
    }
};

struct RC
{
    float z=0;
    float low(float x,float a)
    {
        const float v=a*(x-z), y=z+v;
        z=y+v;
        return y;
    }
    float high(float x,float a) { return x-low(x,a); }
};

inline float pole(float rate,float hz)
{
    const auto g=std::tan(juce::MathConstants<float>::pi*std::min(.43f,hz/rate));
    return g/(1+g);
}


// Topology-preserving state variable filter. Vary damping as well as
// band gain so opposite cuts and boosts have reciprocal responses.
inline float warp(float rate,float hz)
{
    return std::tan(juce::MathConstants<float>::pi*std::min(.44f,hz/rate));
}

struct Band
{
    float a=0,b=0,c=0,d=0;
    static Band make(float g,float q,float gain)
    {
        const float k=1/(q*std::sqrt(gain));
        const float a1=1/(1+g*(g+k));
        return {a1,g*a1,g*g*a1,k*(gain-1)};
    }
};

struct Filter
{
    float s1=0,s2=0;
    float tick(float x,const Band& f)
    {
        const float v=x-s2;
        const float bp=f.a*s1+f.b*v;
        const float lp=s2+f.b*s1+f.c*v;
        s1=2*bp-s1;
        s2=2*lp-s2;
        return x+f.d*bp;
    }
};

struct Frame
{
    float gain, battle;
};

struct Circuit
{
    RC tight, loose, treble, link, smooth, sub;
    Filter hump;
    float envelope=0;

    struct Coefficients
    {
        Band pre;
        float hp, bass, lp, ac, diodeLP, dc, attack, release;
        void prepare(float rate)
        {
            pre=Band::make(warp(rate,980),1.04f,5.8f);
            hp=pole(rate,106);
            bass=pole(rate,34);
            lp=pole(rate,1050);
            ac=pole(rate,48);
            diodeLP=pole(rate,3850);
            dc=pole(rate,23);
            attack=1-std::exp(-1/(rate*.009f));
            release=1-std::exp(-1/(rate*.16f));
        }
    };
    float tick(float x,const Frame& f,const Coefficients& k,const Diodes& clip)
    {
        const float w=f.battle;
        const float lean=tight.high(x,k.hp);
        const float wide=loose.high(x,k.bass);
        const float y=hump.tick(lean,k.pre);
        const float input=treble.low(y+.95f*w*(2.8f*wide-y),k.lp);
        const float magnitude=std::abs(input);
        envelope+=(magnitude-envelope)*(magnitude>envelope ? k.attack : k.release);
        const float sag=1/(1+w*envelope*7);
        const float limit=3.9f*sag;
        const float drive=input*f.gain*sag;
        // Finite op-amp rails, AC coupling, then antiparallel silicon diodes.
        const float rail=std::clamp(drive,-limit*(1-.38f*w),limit);
        float v=link.high(rail,k.ac);
        v=clip(v)*(v<0 ? 1-.32f*w : 1);
        const float out=sub.high(.32f*v+.68f*smooth.low(v,k.diodeLP),k.dc);
        return out*(1-.42f*w*(1-sag));
    }
};

struct Delay
{
    juce::AudioBuffer<float> data;
    int pos=0;
    void prepare(int n) { data.setSize(2,n); reset(); }
    void reset() { data.clear(); pos=0; }
    void process(Block block)
    {
        if (!data.getNumSamples()) return;
        for (size_t i=0; i<block.getNumSamples(); ++i)
        {
            for (size_t c=0; c<block.getNumChannels(); ++c)
                std::swap(block.getChannelPointer(c)[i],data.getWritePointer((int)c)[pos]);
            if (++pos==data.getNumSamples()) pos=0;
        }
    }
};

struct Path
{
    using OS=juce::dsp::Oversampling<float>;
    std::unique_ptr<OS> os;
    juce::AudioBuffer<float> output;
    juce::SmoothedValue<float> weight;
    Delay pad;
    Circuit::Coefficients tuning;
    Circuit circuit[2];
    int ratio=1, delay=0;

    void prepare(int power,float rate,int n)
    {
        ratio=1<<power;
        output.setSize(2,n);
        weight.reset(rate,.012);
        tuning.prepare(rate*ratio);
        if (power)
        {
            os=std::make_unique<OS>(2,power,OS::filterHalfBandFIREquiripple,true,true);
            os->initProcessing(n);
            delay=juce::roundToInt(os->getLatencyInSamples());
        }
    }
    void reset()
    {
        if (os) os->reset();
        pad.reset();
        for (auto& c: circuit) c={};
    }
    void render(Block input,const Frame* controls,const Diodes& clip)
    {
        const auto n=input.getNumSamples(), channels=input.getNumChannels();
        auto result=Block(output).getSubsetChannelBlock(0,channels).getSubBlock(0,n);
        auto work=os ? os->processSamplesUp(input) : result;
        if (!os) work.copyFrom(input);
        for (size_t ch=0; ch<channels; ++ch)
        {
            auto* x=work.getChannelPointer(ch);
            for (size_t i=0; i<n; ++i)
            {
                const Frame& f=controls[i];
                for (int j=0; j<ratio; ++j,++x)
                {
                    *x=circuit[ch].tick(*x,f,tuning,clip);
                }
            }
        }
        if (os) os->processSamplesDown(result);
        pad.process(result);
    }
};


}
