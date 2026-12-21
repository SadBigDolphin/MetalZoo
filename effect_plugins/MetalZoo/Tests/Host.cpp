#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
using namespace juce;
static void check(bool ok, String s)
{
    if (!ok) throw std::runtime_error(s.toStdString());
}
int main(int argc, char** argv) try
{
    ScopedJuceInitialiser_GUI gui;
    check(argc == 2, "Pass bundle path");
    VST3PluginFormat format;
    OwnedArray<PluginDescription> found;
    format.findAllTypesForFile(found,File::getCurrentWorkingDirectory().getChildFile(argv[1]).getFullPathName());
    check(found.size() == 1 && found[0]->name == "Metal Zoo" && !found[0]->isInstrument, "Scan");
    String error;
    auto p = format.createInstanceFromDescription(*found[0],48000,257,error);
    check(p != nullptr,error);
    StringArray names;
    for (auto* q : p->getParameters()) names.add(q->getName(128));
    std::cout << names.joinIntoString(", ") << std::endl;
    for (auto name : {"Level","High","Distortion","Low","Middle","Mid Freq","Frost","Swarm","War","Necro","Feedback","Bunker","Bypass","Oversampling"})
    {
        int i = names.indexOf(name);
        check(i >= 0 && names.indexOf(name,false,i + 1) < 0, String("Missing or duplicate ") + name);
        auto* q = p->getParameters()[i];
        check(q->isAutomatable(), name);
        if (q->getName(128) == "Level")
            check(std::abs(q->getDefaultValue() - .5f) < .001f && std::abs(q->getValue() - .5f) < .001f,
                  "Level must start at 50%");
        const float goal = q->getNumSteps() == 2 ? 1.f : q->getNumSteps() == 3 ? .5f : .35f;
        q->setValueNotifyingHost(goal);
        MemoryBlock state;
        p->getStateInformation(state);
        q->setValueNotifyingHost(.0f);
        p->setStateInformation(state.getData(),(int)state.getSize());
        check(std::abs(q->getValue() - goal) < .002f,String("Recall ") + name);
        q->setValueNotifyingHost(q->getDefaultValue());
    }
    for (int channels : {1,2})
    for (int rate : {44100,48000,96000})
    {
        p->setPlayConfigDetails(channels,channels,rate,257);
        check(p->getTotalNumInputChannels() == channels && p->getTotalNumOutputChannels() == channels,"Bus");
        p->prepareToPlay(rate,257);
        AudioBuffer<float> b(channels,257);
        MidiBuffer m;
        float peak = 0;
        const int latency = p->getLatencySamples();
        for (int k = 0; k < 120; ++k)
        {
            b.clear();
            for (int i = 0; i < 257; ++i)
                b.setSample(0,i,.13f * std::sin(MathConstants<double>::twoPi * 136 * (k*257+i) / rate));
            p->getParameters()[names.indexOf("Distortion")]->setValueNotifyingHost(k / 119.f);
            p->getParameters()[names.indexOf("War")]->setValueNotifyingHost(float((k/21)%3)*.5f);
            p->getParameters()[names.indexOf("Swarm")]->setValueNotifyingHost(1-k/119.f);
            p->getParameters()[names.indexOf("Feedback")]->setValueNotifyingHost(float((k/7)%2));
            p->getParameters()[names.indexOf("Oversampling")]->setValueNotifyingHost(float((k/15)%3) * .5f);
            p->processBlock(b,m);
            check(p->getLatencySamples() == latency && latency > 0, "Latency changed");
            if (channels == 2) check(b.getMagnitude(1,0,257) == 0, "Crosstalk");
            for (int i = 0; i < 257; ++i)
            {
                const float v = b.getSample(0,i);
                check(std::isfinite(v) && std::abs(v) < 1, "Invalid output");
                peak = std::max(peak,std::abs(v));
            }
        }
        check(peak > .06f, "Silent or bypassed");
        std::cout << rate << " Hz, " << channels << " ch, latency " << latency << ", peak " << peak << std::endl;
        p->releaseResources();
    }
    return 0;
}
catch (const std::exception& e) { std::cerr << e.what() << std::endl; return 1; }
