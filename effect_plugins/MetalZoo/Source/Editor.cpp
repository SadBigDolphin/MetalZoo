#include "Processor.h"
#include "Panel.h"

namespace metalzoo
{
class Editor final : public juce::AudioProcessorEditor
{
    std::unique_ptr<juce::Component> panel;
    int logicalWidth=panelWidth;
    void expand(bool open)
    {
        logicalWidth=panelWidth+(open ? extensionWidth : 0);
        const int h=getHeight()>0 ? getHeight() : 738;
        getConstrainer()->setFixedAspectRatio(double(logicalWidth)/panelHeight);
        setResizeLimits(logicalWidth*7/10,panelHeight*7/10,logicalWidth*3/2,panelHeight*3/2);
        setSize(juce::roundToInt(h*double(logicalWidth)/panelHeight),h);
    }
public:
    explicit Editor(Processor& p) : AudioProcessorEditor(p)
    {
        Bindings bindings;
        for (int i=0; i<Control::count; ++i)
            bindings[i]=p.state.getParameter(definitions[i].id);
        panel=makePanel(bindings,p.activity,[this](bool open){ expand(open); });
        addAndMakeVisible(*panel);
        setResizable(true,true);
        expand(false);
    }
    void resized() override
    {
        panel->setTransform(juce::AffineTransform::scale(getWidth()/float(logicalWidth),getHeight()/float(panelHeight)));
    }
};
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
}
