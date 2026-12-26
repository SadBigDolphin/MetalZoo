#include "../Source/Processor.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>
using namespace juce;
using namespace metalzoo;
static void check(bool ok, String msg)
{
    if (!ok) throw std::runtime_error(msg.toStdString());
}
static void saveImage(File f, Image image)
{
    FileOutputStream stream(f);
    stream.setPosition(0);
    stream.truncate();
    check(PNGImageFormat().writeImageToStream(image,stream),"PNG");
}
static void manifest(Processor& p,File path)
{
    auto doc = JSON::parse(path);
    auto* params = doc["parameters"].getArray();
    check(doc["plugin"].toString() == p.getName() && doc["version"].toString() == JucePlugin_VersionString
          && params && params->size() == p.getParameters().size(),"Manifest");
    StringArray seen;
    for (int i=0; i<params->size(); ++i)
    {
        auto item = params->getReference(i);
        auto* q = p.state.getParameter(item["id"].toString());
        check(q && p.getParameters()[i] == q && q->getName(64) == item["name"].toString(),"Name/ID");
        check(!seen.contains(q->getName(64),true) && q->isAutomatable(),"Duplicate name or missing automation");
        seen.add(q->getName(64));
        auto range = q->getNormalisableRange();
        auto close = [](float a, float b) { return std::abs(a-b)<.0001f; };
        check(close(q->convertFrom0to1(q->getDefaultValue()),(float)item["default"]),"Default");
        if (auto* choices = item["choices"].getArray())
        {
            check(item["type"].toString()=="choice" && dynamic_cast<AudioParameterChoice*>(q)
                  && q->getNumSteps() == choices->size(),"Choice count");
            for (int n=0; n<choices->size(); ++n)
                check(q->getText(q->convertTo0to1((float)n),64) == (*choices)[n].toString(),"Choice text");
        }
        else if (item["type"].toString()=="bool") check(q->isBoolean(),"Bool");
        else check(item["type"].toString()=="float" && dynamic_cast<AudioParameterFloat*>(q)
                   && close(range.start,item["min"]) && close(range.end,item["max"]) &&
                   close(range.skew,item["skew"]) && close(range.interval,item["step"]) &&
                   q->getLabel() == item["unit"].toString(),"Range");
        for (float t : {0.f,.5f,1.f})
            if (q->getNumSteps() > 2 || t != .5f)
                check(close(q->convertTo0to1(q->convertFrom0to1(t)),t),"Round trip");
    }
    auto* freq=p.state.getParameter("midFreq");
    check(std::abs(freq->convertFrom0to1(.5f)-1000)<.01f,"Log taper");
    auto previous=p.state.copyState();
    previous.removeChild(previous.getChildWithProperty("id","oversampling"),nullptr);
    MemoryBlock bytes;
    AudioProcessor::copyXmlToBinary(*previous.createXml(),bytes);
    p.state.getParameter("oversampling")->setValueNotifyingHost(0);
    p.setStateInformation(bytes.getData(),(int)bytes.getSize());
    check(p.settings()[oversampling]==1, "Missing oversampling should recover 4x");
}
constexpr int rate = 48000;
// Identical automation events split into different host buffer lengths.
static void partitions()
{
    auto render = [](int block)
    {
        auto s=defaults();
        for (int i=frost; i<=bunker; ++i) s[i]=74;
        Engine fx;
        fx.prepare(rate,127,s);
        AudioBuffer<float> data(2,8192);
        Random noise(1983);
        for (int i=0; i<data.getNumSamples(); ++i)
            for (int c=0; c<2; ++c) data.setSample(c,i,noise.nextFloat()*.2f-.1f);
        for (int i=0; i<8192; i+=block)
        {
            s[oversampling]=float((i/1024)%3);
            s[dist]=15.f+(i/1024)*12;
            s[midFreq]=230.f+(i/1024)*500;
            s[bypass]=(i/1024)==3 ? 1.f : 0.f;
            AudioBuffer<float> sub(data.getArrayOfWritePointers(),2,i,block);
            fx.process(sub,s);
        }
        return data;
    };
    auto a = render(32), b = render(1024);
    for (int c=0; c<2; ++c)
        for (int i=0; i<8192; ++i)
            check(std::abs(a.getSample(c,i) - b.getSample(c,i)) < .00002f,"Block-size dependent output");
}
static void demo(Processor& p,File f)
{
    // Short synthetic plucked-string riff. Repeat the exact same input for A/B.
    constexpr int beat = 12000, size = 12 * beat;
    AudioBuffer<float> riff(1,size);
    riff.clear();
    Random rnd(74);
    auto pluck = [&](int start,int note,int length,float gain,bool muted)
    {
        const int n = roundToInt(rate / MidiMessage::getMidiNoteInHertz(note) - .5);
        std::vector<float> ring(n);
        for (auto& v:ring) v = rnd.nextFloat()-.5f;
        float z=0;
        for (int i=0; i<length; ++i)
        {
            auto& s = ring[i%n];
            float current = s;
            s = (muted ? .91f : .993f)*.5f*(s + ring[(i+1)%n]);
            z += .24f*(current-z);
            float env = jmin(1.f,i/55.f,(length-i)/850.f);
            riff.addSample(0,start+i,z*gain*env);
        }
    };
    for (int i : {0,1,2,4,5,6,8})
    {
        int root = i == 2 ? 43 : i == 6 ? 45 : 40;
        bool muted = i%4 < 2;
        for (int s=0; s<3; ++s)
            pluck(i*beat+90*s,root+s*7-(s==2 ? 2 : 0),muted ? 9300 : i == 8 ? 42000 : 23000,.42f,muted);
    }
    AudioBuffer<float> result(1,size*6);
    MidiBuffer midi;
    constexpr int patches[]={-1,0,2,3,4,8};
    for (int j=0; j<6; ++j)
    {
        AudioBuffer<float> audio(riff);
        if (j)
        {
            for (int k=1; k<bypass; ++k)
            {
                auto* q=p.state.getParameter(definitions[k].id);
                q->setValueNotifyingHost(q->convertTo0to1(presets[patches[j]].values[k-1]));
            }
            p.prepareToPlay(rate,257);
            p.processBlock(audio,midi);
        }
        const float rms=audio.getRMSLevel(0,0,size);
        std::cout<<"Demo "<<j<<" RMS "<<rms<<", peak "<<audio.getMagnitude(0,size)<<std::endl;
        check(rms>.005f,"Demo silent");
        audio.applyGain(jmin(.78f/audio.getMagnitude(0,size),.085f/rms));
        audio.applyGainRamp(0,1440,0,1);
        audio.applyGainRamp(size-1440,1440,1,0);
        result.copyFrom(0,j*size,audio,0,0,size);
    }
    auto file = f.createOutputStream();
    check(file && file->setPosition(0) && file->truncate().wasOk(),"WAV file");
    std::unique_ptr<OutputStream> stream(std::move(file));
    auto writer = WavAudioFormat().createWriterFor(stream,AudioFormatWriterOptions()
                 .withSampleRate(rate).withNumChannels(1).withBitsPerSample(24));
    check(writer && writer->writeFromAudioSampleBuffer(result,0,result.getNumSamples()),"WAV");
}



static void effects()
{
    Engine fx;
    auto s=defaults();
    fx.prepare(rate,93,s);
    const int length=24000;
    auto render=[&](Settings f)
    {
        fx.reset(f);
        AudioBuffer<float> a(1,length);
        for (int i=0; i<length; ++i)
            a.setSample(0,i,.11f*std::sin(i*.043f)+.06f*std::sin(i*.17255f));
        fx.process(a,f);
        return a;
    };
    auto dry=render(s);
    for (int i=frost; i<=bunker; ++i)
    {
        auto patch=s;
        patch[i]=100;
        auto audio=render(patch);
        audio.addFrom(0,0,dry,0,0,length,-1);
        const float rms=audio.getRMSLevel(0,0,length);
        std::cout<<definitions[i].name<<" delta "<<rms<<std::endl;
        check(rms>.0005f,"No effect");
    }
    for (int q=0; q<3; ++q)
    {
        s[oversampling]=(float)q;
        s[bypass]=1;
        auto a=render(s);
        for (int i=fx.latencySamples(); i<length; ++i)
        {
            int j=i-fx.latencySamples();
            check(a.getSample(0,i)==.11f*std::sin(j*.043f)+.06f*std::sin(j*.17255f),"Bypass delay");
        }
        for (int i=0; i<bypass; ++i) s[i]=definitions[i].max;
        s[bypass]=0;
        auto loud=render(s);
        check(loud.getMagnitude(0,length)<1,"Excessive peak");
        AudioBuffer<float> silence(1,rate*3);
        silence.clear();
        fx.process(silence,s);
        for (int i=0; i<rate*3; ++i)
            check(std::isfinite(silence.getSample(0,i)) && std::abs(silence.getSample(0,i))<1,"Unstable FX");
        check(silence.getMagnitude(rate*5/2,rate/2)<.0001f,"Excessive tail");
    }
}

static void response()
{
    // Measure a folded fifth harmonic using a coherent 100 ms window.
    Engine fx;
    auto s=defaults();
    s[dist]=91;
    s[level]=26;
    fx.prepare(rate,256,s);
    auto amplitude=[&](float hz,float bin)
    {
        fx.reset(s);
        AudioBuffer<float> tone(1,9600);
        for (int i=0; i<9600; ++i)
            tone.setSample(0,i,.24f*(float)std::sin(MathConstants<double>::twoPi*i*hz/rate));
        fx.process(tone,s);
        double re=0,im=0;
        for (int i=4800; i<9600; ++i)
        {
            const auto phase=MathConstants<double>::twoPi*i*bin/rate;
            re+=tone.getSample(0,i)*std::cos(phase);
            im+=tone.getSample(0,i)*std::sin(phase);
        }
        return std::hypot(re,im)/2400;
    };
    double native=0;
    for (int q=0; q<=2; ++q)
    {
        s[oversampling]=(float)q;
        const auto fold=amplitude(7000,13000);
        std::cout<<qualities[q]<<" 13 kHz alias "<<fold<<std::endl;
        if (q==0) native=fold;
        else check(fold<native*.3,"Clipping alias rejection");
    }
    s[middle]=0;
    s[oversampling]=1;
    for (float hz:{200.f,1000.f,5000.f})
    {
        s[midFreq]=hz;
        s[middle]=0;
        const auto flat=amplitude(hz,hz);
        for (float db:{-15.f,15.f})
        {
            s[middle]=db;
            const auto gain=Decibels::gainToDecibels(amplitude(hz,hz)/flat);
            check(std::abs(gain-db)<.1,"Mid EQ range at "+String(hz));
        }
    }
    s[level]=0;
    check(amplitude(440,440)==0,"Output mute");
}

static void instances()
{
    Processor a,b,reference;
    MemoryBlock state;
    for (auto* p:{&a,&b,&reference})
    {
        for (auto* q:p->getParameters()) q->setValueNotifyingHost(q==p->getBypassParameter() ? 0.f : .75f);
        p->prepareToPlay(rate,91);
    }
    a.getStateInformation(state);
    const auto saved=a.settings();
    MidiBuffer midi;
    AudioBuffer<float> left(2,157),right(2,157);
    for (int i=0; i<30; ++i)
    {
        if (i==11)
        {
            for (auto* q:a.getParameters()) q->setValueNotifyingHost(0);
            a.reset();
        }
        left.clear();
        left.setSample(0,42,.22f);
        right.makeCopyOf(left);
        b.processBlock(left,midi);
        reference.processBlock(right,midi);
        left.addFrom(0,0,right,0,0,157,-1);
        check(left.getMagnitude(0,157)==0 && b.settings()==saved,"Instance isolation");
    }
    a.setStateInformation(state.getData(),(int)state.getSize());
    check(a.settings()==saved,"Processor state round trip");
}

static void views(File out)
{
    Processor p;
    std::unique_ptr<AudioProcessorEditor> editor(p.createEditor());
    editor->setSize(560,820);
    auto snapshot=[&](String name)
    {
        saveImage(out.getChildFile(name+".png"),editor->createComponentSnapshot(editor->getLocalBounds()));
    };
    auto widget=[&](String name)->Component*
    {
        for (auto* child:editor->getChildren())
            for (auto* c:child->getChildren())
                if (c->getName()==name) return c;
        throw std::runtime_error("Missing control: "+name.toStdString());
    };
    auto click=[&](String name)
    {
        auto* b=dynamic_cast<Button*>(widget(name));
        check(b && b->onClick!=nullptr,"Missing handler");
        if (b->getClickingTogglesState()) b->setToggleState(!b->getToggleState(),dontSendNotification);
        b->onClick();
    };
    snapshot("MetalZoo");
    click("UNLEASH  >");
    check(editor->getWidth()==860,"Expansion");
    click("<");
    check(std::abs(p.settings()[swarm]-87)<.01f,"Preset");
    snapshot("Unleash");
    for (int i=0; i<5; ++i)
    {
        p.activity.store(.26f);
        Thread::sleep(42);
        Timer::callPendingTimersSynchronously();
    }
    snapshot("Playing");
    click("RESET FX");
    check(p.settings()[swarm]==0 && std::abs(p.settings()[dist]-93)<.01f,"Reset");
    click("UNLEASH  >");
    click(">");
    p.getBypassParameter()->setValueNotifyingHost(1);
    snapshot("Sleeping");
    editor.reset();
    p.state.getParameter("midFreq")->setValueNotifyingHost(.5f);
    editor.reset(p.createEditor());
    check(std::abs(dynamic_cast<Slider*>(widget("Mid Freq"))->getValue()-1000)<.01,"Reopen editor");
    check(dynamic_cast<Button*>(widget("Bypass"))->getToggleState(),"Bypass recall");
}

int main() try
{
    ScopedJuceInitialiser_GUI gui;
    auto root=File::getCurrentWorkingDirectory();
    auto out=root.getChildFile("build/effect_plugins/MetalZoo");
    Processor p;
    check(p.state.getRawParameterValue("oversampling")->load()==0, "Oversampling must start off");
    manifest(p,root.getChildFile("effect_plugins/MetalZoo/parameters.json"));
    partitions();
    effects();
    response();
    instances();
    views(out);
    demo(p,out.getChildFile("MetalZoo.wav"));
    std::cout<<"Metal Zoo checks passed"<<std::endl;
    return 0;
}
catch (const std::exception& e) { std::cerr << e.what() << std::endl; return 1; }
