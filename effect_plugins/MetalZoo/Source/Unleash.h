#pragma once
#include "Circuit.h"

namespace metalzoo
{
// Single-writer fractional taps. Reserve the longest delay during prepare.
struct History
{
    std::vector<float> data;
    int cursor=0;
    float samplesPerMs=0;
    void prepare(float rate)
    {
        samplesPerMs=rate*.001f;
        data.resize((int)std::ceil(50*samplesPerMs)+2);
    }
    void reset() { std::fill(data.begin(),data.end(),0.f); cursor=0; }
    void push(float v)
    {
        if (--cursor<0) cursor=(int)data.size()-1;
        data[(size_t)cursor]=v;
    }
    float tap(float ms) const
    {
        const float offset=ms*samplesPerMs;
        const int i=(int)offset, n=(int)data.size();
        int a=cursor+i;
        if (a>=n) a-=n;
        const int b=a+1==n ? 0 : a+1;
        return data[a]+(offset-i)*(data[b]-data[a]);
    }
};

struct Tone
{
    Band thump, bite, cold, ice;
    float bass, sweep, shelf, roomLP, roomHP, tapeHP, tapeLP, dc, rate;
    void prepare(float sr)
    {
        rate=sr;
        bass=warp(sr,105);
        sweep=juce::MathConstants<float>::pi/sr;
        shelf=warp(sr,3200);
        thump=Band::make(bass,1.35f,2.35f);
        bite=Band::make(warp(sr,4898),1.6f,2.6f);
        cold=Band::make(warp(sr,415),.67f,.31f);
        ice=Band::make(warp(sr,2950),1.75f,2.4f);
        roomLP=pole(sr,2410);
        roomHP=pole(sr,92);
        tapeHP=pole(sr,273);
        tapeLP=pole(sr,2920);
        dc=pole(sr,18);
    }
};

struct Eq
{
    Band bass, mids;
    float shelf, boost;
    void set(const Tone& t,const Settings& s)
    {
        bass=Band::make(t.bass,.81f,juce::Decibels::decibelsToGain(s[low]));
        mids=Band::make(std::tan(std::min(1.38f,t.sweep*s[midFreq])),1.12f,
                        juce::Decibels::decibelsToGain(s[middle]));
        const float gain=juce::Decibels::decibelsToGain(s[high]);
        const float g=t.shelf*std::sqrt(gain);
        shelf=g/(1+g);
        boost=gain-1;
    }
};

// A pair of tuned acoustic return paths. Each rotation is contracted
// even with the control fully up. Soft limiting bounds the audible return.
struct Return
{
    float x=0,y=0,c=0,s=0;
    void prepare(float rate,float hz)
    {
        const float theta=juce::MathConstants<float>::twoPi*hz/rate;
        c=std::cos(theta);
        s=std::sin(theta);
    }
    float tick(float in,float radius)
    {
        const float nx=radius*(c*x-s*y)+in;
        y=radius*(s*x+c*y);
        x=nx;
        return x/(1+std::abs(x));
    }
};

struct Channel
{
    History voices, tape, room;
    Filter thump, bite, bass, mid, cold, ice;
    RC shelf, roomHP, roomLP, tapeHP, tapeLP, dc;
    Return howl[2];
    double phase=0;
    float reflected=0;
    void prepare(float sr)
    {
        for (auto* h:{&voices,&tape,&room}) h->prepare(sr);
        howl[0].prepare(sr,1318.51f);
        howl[1].prepare(sr,2093.f);
    }
    void reset()
    {
        for (auto* h:{&voices,&tape,&room}) h->reset();
        thump=bite=bass=mid=cold=ice={};
        shelf=roomHP=roomLP=tapeHP=tapeLP=dc={};
        for (auto& r:howl) r.x=r.y=0;
        phase=0;
        reflected=0;
    }
    static float colour(float x) { return x/std::sqrt(1+x*x); }

    float tick(float x,const Settings& f,const Tone& t,const Eq& eq)
    {
        const float a=f[frost], b=f[swarm], n=f[necro], r=f[bunker], h=f[feedback];
        x=bite.tick(thump.tick(x,t.thump),t.bite)*.33f;
        x=bass.tick(x,eq.bass);
        x+=eq.boost*shelf.high(x,eq.shelf);
        x=mid.tick(x,eq.mids);
        x+=a*(ice.tick(cold.tick(x,t.cold),t.ice)-x);

        phase+=juce::MathConstants<double>::twoPi/t.rate;
        if (phase>=juce::MathConstants<double>::twoPi*100) phase-=juce::MathConstants<double>::twoPi*100;
        const float p=(float)phase;
        voices.push(x);
        if (b>0)
        {
            const float u=voices.tap(7+1.8f*std::sin(.37f*p)+.28f*std::sin(1.7f*p));
            const float v=voices.tap(14+2.5f*std::sin(.59f*p+.8f));
            const float w=voices.tap(23+3.7f*std::sin(.83f*p+2)+.49f*std::sin(2.7f*p));
            x+=b*(.27f*colour(3*u)+.22f*colour(4*v)+.19f*colour(6*w)-.44f*x);
        }

        const float radius=1-(7+620*(1-h)*(1-h))/t.rate;
        const float send=x*(700/t.rate)*h;
        const float ring=howl[0].tick(send,radius)+.6f*howl[1].tick(send,radius);
        x+=h*.38f*ring;

        room.push(x+.44f*r*reflected);
        const float early=.31f*room.tap(6.7f)-.24f*room.tap(11.9f)+.19f*room.tap(17.2f)
                         +.14f*room.tap(28.1f)-.12f*room.tap(41.7f);
        reflected=roomLP.low(roomHP.high(early,t.roomHP),t.roomLP);
        x+=r*(.65f*colour(reflected*4)-.14f*x);

        tape.push(x);
        if (n>0)
        {
            const float wow=1.4f+.68f*std::sin(.73f*p)+.13f*std::sin(6.19f*p+.4f*std::sin(.3f*p));
            const float worn=tapeLP.low(tapeHP.high(tape.tap(n*n*wow),t.tapeHP),t.tapeLP);
            const float scale=2048-1984*n;
            const float crushed=std::round(scale*colour(worn*(1+3*n)))/scale;
            x+=n*(.69f*crushed-x);
        }
        else tapeLP.z=tapeHP.z=0;
        const float out=dc.high(x,t.dc)*f[level];
        // Unity slope in the working range, including on quiet feedback tails.
        const float excess=std::abs(out)-.78f;
        return excess>0 ? std::copysign(.78f+.2f*excess/(.2f+excess),out) : out;
    }
};
}
