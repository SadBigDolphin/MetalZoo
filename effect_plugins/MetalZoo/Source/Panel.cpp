#include "Panel.h"
#include <ZooArt.h>

namespace metalzoo
{
namespace
{
using namespace juce;
const Colour ink(0xff101013), orange(0xffff822e), pearl(0xffeeeae2), muted(0xffaaa7a4);

void label(Graphics& g,const String& s,int x,int y,int w,float h,Colour c=pearl)
{
    g.setColour(c);
    g.setFont(Font(FontOptions("Bahnschrift",h,Font::bold)).withExtraKerningFactor(.06f));
    g.drawText(s,x-w/2,y-12,w,24,Justification::centred,false);
}

ColourGradient metal(float r)
{
    ColourGradient grad(Colour(0xff626268),-r,-r,Colour(0xff75747a),r,r,false);
    grad.addColour(.18,Colours::white);
    grad.addColour(.39,Colour(0xff9f9da2));
    grad.addColour(.52,Colour(0xfff9fcff));
    grad.addColour(.78,Colour(0xff817e82));
    grad.addColour(.88,Colour(0xffebebf6));
    return grad;
}
void disc(Graphics& g,float r) { g.fillEllipse(-r,-r,2*r,2*r); }

struct Knob final : Slider
{
    int index=0;
    double snapValue(double v,DragMode mode) override
    {
        if (mode!=notDragging && definitions[index].min<0 && std::abs(v)<.36) return 0;
        return v;
    }
    void paint(Graphics& g) override
    {
        const float angle=((float)valueToProportionOfLength(getValue())-.5f)*4.74f;
        const bool over=isMouseOverOrDragging() || hasKeyboardFocus(true);
        const bool bipolar=definitions[index].min<0;
        const float zero=bipolar ? 0.f : -2.37f;
        g.addTransform(AffineTransform::scale(getWidth()/120.f));
        g.addTransform(AffineTransform::translation(60,60));
        auto pt=[](float a,float r){ return Point<float>(std::sin(a)*r,-std::cos(a)*r); };
        for (int i=-8; i<=8; ++i)
        {
            const float a=i*2.37f/8;
            g.setColour(i==0 || (a>=std::min(angle,zero) && a<=std::max(angle,zero)) ? orange : muted);
            g.drawLine({pt(a,50),pt(a,i%4==0 ? 59 : 54)},i%4==0 ? 2.8f : 1.4f);
        }
        g.setColour(Colours::black.withAlpha(.58f));
        g.fillEllipse(-46,-39,92,92);
        g.setGradientFill(ColourGradient(Colour(0xff68676a),0,-46,Colours::black,0,24,false));
        disc(g,46);
        g.setColour(Colour(0xff101012));
        disc(g,44);
        for (int i=0; i<48; ++i)
        {
            const float a=i*MathConstants<float>::twoPi/48;
            g.setColour(pearl.withAlpha(.14f+.08f*std::cos(a)));
            g.drawLine({pt(a,37),pt(a,44)},2.1f);
        }
        g.setGradientFill(ColourGradient(Colour(0xff868487),-12,-35,ink,6,19,false));
        disc(g,38);
        g.setGradientFill(ColourGradient(Colour(0xff3c3c40),-20,-32,Colour(0xff151518),15,34,false));
        disc(g,36.6f);
        g.setColour(over ? pearl : orange);
        g.drawLine({pt(angle,over ? 29.f : 14.f),pt(angle,43)},5);
        if (over)
        {
            const auto value=getValue();
            String s(value,index==midFreq ? 0 : 1);
            if (bipolar && value>0) s="+"+s;
            label(g,s,0,-5,58,19);
            label(g,definitions[index].unit,0,11,48,12,orange);
        }
    }
    void mouseEnter(const MouseEvent& e) override { Slider::mouseEnter(e); repaint(); }
    void mouseExit(const MouseEvent& e) override { Slider::mouseExit(e); repaint(); }
};

struct Key final : Button
{
    Key() : Button("") { setMouseCursor(MouseCursor::PointingHandCursor); }
    void paintButton(Graphics& g,bool over,bool down) override
    {
        const auto b=getLocalBounds().toFloat().reduced(2);
        const bool on=getToggleState();
        g.setColour(on ? orange : over ? Colour(0xff383438) : Colour(0xff101012));
        g.fillRoundedRectangle(b,4);
        g.setColour(over || down || hasKeyboardFocus(true) || on ? pearl : Colour(0xff6b6765));
        g.drawRoundedRectangle(b,4,1.2f);
        label(g,getButtonText(),getWidth()/2,getHeight()/2,getWidth()-6,16,on ? ink : pearl);
    }
};

struct Stomp final : Button
{
    Stomp() : Button("Bypass")
    {
        setClickingTogglesState(true);
        setMouseCursor(MouseCursor::PointingHandCursor);
    }
    void paintButton(Graphics& g,bool over,bool down) override
    {
        g.addTransform(AffineTransform::translation(52,51));
        Path nut;
        nut.addPolygon({0,0},6,48,MathConstants<float>::halfPi);
        g.setColour(ink.withAlpha(.23f));
        g.fillPath(nut,AffineTransform::translation(1,5));
        g.setGradientFill(metal(46));
        g.fillPath(nut);
        g.setColour(ink);
        g.strokePath(nut,PathStrokeType(1.2f));
        disc(g,39);
        g.setGradientFill(metal(34));
        disc(g,37);
        g.setColour(ink);
        disc(g,31);
        g.addTransform(AffineTransform::translation(0,down ? 1.f : -4.f));
        g.setGradientFill(metal(30));
        disc(g,30);
        g.setGradientFill(ColourGradient(pearl,-18,-26,Colour(0xff98969c),11,25,false));
        disc(g,25);
        g.setColour(over || hasKeyboardFocus(true) ? orange : pearl.withAlpha(.8f));
        g.drawEllipse(-26,-26,52,52,1.6f);
    }
};

// Follow the transparent seams between instruments rather than slicing
// rectangular cells through the goat's horns or the drummer's cymbals.
struct BandArt
{
    Image logo, poses[3][5];
    BandArt()
    {
        const auto sheet=ImageCache::getFromMemory(ZooArt::Band_png,ZooArt::Band_pngSize);
        auto cut=[&](std::initializer_list<Point<float>> points)
        {
            Path shape;
            shape.startNewSubPath(*points.begin());
            for (auto i=points.begin()+1; i!=points.end(); ++i) shape.lineTo(*i);
            shape.closeSubPath();
            const auto bounds=shape.getBounds().getSmallestIntegerContainer();
            Image result(Image::ARGB,bounds.getWidth(),bounds.getHeight(),true);
            Graphics g(result);
            g.setOrigin(-bounds.getX(),-bounds.getY());
            g.reduceClipRegion(shape);
            g.drawImageAt(sheet,0,0);
            return result;
        };
        logo=cut({{0,0},{1254,0},{1254,378},{980,378},{980,369},{646,369},{630,392},{620,392},{610,370},{240,370},{240,380},{0,380}});
        poses[0][0]=cut({{0,398},{250,398},{250,564},{225,585},{225,701},{0,701}});
        poses[0][2]=cut({{450,370},{601,370},{624,398},{655,370},{756,370},{756,525},{733,544},{729,673},{717,698},{457,698},{457,600},{482,554},{482,497},{450,479}});
        poses[0][3]=cut({{756,402},{985,402},{985,551},{1006,623},{1000,699},{717,699},{729,673},{733,544},{756,525}});
        poses[0][4]=cut({{985,402},{1254,402},{1254,699},{1000,699},{1006,623},{985,551}});
        poses[1][0]=cut({{0,722},{238,722},{238,863},{227,906},{227,1020},{0,1020}});
        poses[1][2]=cut({{452,701},{740,701},{740,835},{727,850},{731,951},{708,1018},{438,1018},{448,951},{452,944}});
        poses[1][3]=cut({{740,709},{983,709},{983,835},{1005,911},{1000,1018},{708,1018},{731,951},{727,850},{740,835}});
        poses[1][4]=cut({{983,726},{1254,726},{1254,1018},{1000,1018},{1005,911},{983,835}});
        poses[2][0]=cut({{0,1054},{207,1054},{207,1138},{223,1180},{223,1254},{0,1254}});
        poses[2][2]=sheet.getClippedImage({467,1026,281,228});
        poses[2][3]=sheet.getClippedImage({748,1026,238,228});
        poses[2][4]=sheet.getClippedImage({986,1026,268,228});

        // Keep the original band intact and fit the new singer to the same stage.
        const auto cat=ImageCache::getFromMemory(ZooArt::WarCat_png,ZooArt::WarCat_pngSize);
        poses[0][1]=cat.getClippedImage({90,0,590,720}).rescaled(241,294,Graphics::highResamplingQuality);
        poses[1][1]=cat.getClippedImage({716,72,602,646}).rescaled(237,254,Graphics::highResamplingQuality);
        const auto asleep=ImageCache::getFromMemory(ZooArt::SleepingCat_png,ZooArt::SleepingCat_pngSize);
        poses[2][1]=asleep.getClippedImage({92,18,1380,968}).rescaled(257,180,Graphics::highResamplingQuality);
    }
};

class Panel final : public Component, private Timer
{
    std::atomic<float>& activity;
    BandArt art;
    Knob knobs[bypass];
    Key quality[3],unleash,reset,previous,next,patch;
    Stomp foot;
    std::unique_ptr<SliderParameterAttachment> sliders[bypass];
    std::unique_ptr<ParameterAttachment> os;
    std::unique_ptr<ButtonParameterAttachment> power;
    float energy=0, phase=0, time=0;
    int current=0;
    Bindings bindings;
    void write(int index,float actual)
    {
        auto& p=*bindings[index];
        p.beginChangeGesture();
        p.setValueNotifyingHost(p.convertTo0to1(actual));
        p.endChangeGesture();
    }

    float amount(int i) const { return (float)knobs[i].getValue()*.01f; }
    void timerCallback() override
    {
        const float peak=activity.exchange(0);
        const float target=foot.getToggleState() ? 0 : jlimit(0.f,1.f,peak*5);
        const float old=energy;
        energy+=(target>energy ? .68f : .14f)*(target-energy);
        if (energy<.005f) energy=0;
        if (energy>0) phase=std::fmod(phase+.21f+.54f*amount(dist),MathConstants<float>::twoPi);
        if (old!=energy || energy>0 || (!foot.getToggleState() && amount(frost)+amount(swarm)+amount(war)>0))
        {
            time=std::fmod(time+1.f/30,600.f);
            repaint(13,465,534,156);
        }
    }

    void stage(Graphics& g)
    {
        Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(14,466,532,152);
        const bool off=foot.getToggleState();
        const float heat=off ? 0 : amount(war);
        const float snow=off ? 0 : amount(frost);
        const float flies=off ? 0 : amount(swarm);
        if (heat>0)
        {
            for (int i=0; i<44; ++i)
            {
                const float x=12.f*i+21, height=heat*(83+44*std::sin(i*7.2f+time*5)+16*energy);
                Path fire;
                fire.startNewSubPath(x-21,613);
                fire.quadraticTo(x-10,580,x+9*std::sin(i+time*7),613-height);
                fire.quadraticTo(x+8,613-height*.3f,x+25,613);
                g.setGradientFill(ColourGradient(orange.withAlpha(.92f*heat),x,613,
                    Colour(0xffee3109).withAlpha(.35f*heat),x,613-height,false));
                g.fillPath(fire);
            }
        }
        g.setOpacity(1);
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        constexpr float centre[]={71,168,278,392,493};
        for (int i:{0,4,3,1,2})
        {
            const float beat=std::sin(phase+.41f*i);
            const int pose=off ? 2 : energy>.14f && beat<-.22f ? 1 : 0;
            const auto& img=art.poses[pose][i];
            const float size=off ? .39f : i==2 ? .42f : .377f;
            const float lift=off ? 0 : energy*(5+4*amount(dist))*(1+beat)*.5f;
            const float bottom=612-lift;
            auto transform=AffineTransform::translation(-.5f*img.getWidth(),-(float)img.getHeight())
                .scaled(size).translated(centre[i],bottom);
            g.drawImageTransformed(img,transform);
            if (off)
            {
                Graphics::ScopedSaveState local(g);
                const int y=roundToInt(bottom-img.getHeight()*size);
                label(g,"z",(int)centre[i]+9,y-3,20,14,muted);
                label(g,"Z",(int)centre[i]+19,y-14,20,17,pearl);
            }
            if (i==2 && pose==0)
            {
                Graphics::ScopedSaveState local(g);
                g.addTransform(AffineTransform::translation(centre[i]-12,bottom-23)
                    .rotated(-.29f,centre[i]-12,bottom-23));
                g.setColour(ink);
                g.fillRect(-13,-3,26,6);
                g.setColour(pearl);
                g.setFont(Font(FontOptions(4.1f,Font::bold)));
                g.drawText("BLACK GOAT",-13,-4,26,8,Justification::centred);
            }
        }
        for (int i=0; i<88*snow; ++i)
        {
            const float x=18+std::fmod(i*137.f+time*42,524.f);
            const float y=467+std::fmod(i*19.f+time*(45+i%9*7),150.f);
            g.setColour(Colour(0xffcbefff).withAlpha(.76f));
            g.fillEllipse(x,y,1.7f+i%3,1.7f+i%3);
        }
        for (int i=0; i<24*flies; ++i)
        {
            const float x=51+std::fmod(i*79.f,452.f)+29*std::cos(2*time+i*9);
            const float y=491+i%6*5+15*std::sin(4*time+i*3);
            g.setColour(pearl.withAlpha(.8f));
            for (int sign:{-1,1}) g.fillEllipse(x+sign*3,y-3,4,3);
            g.setColour(Colours::black);
            g.fillEllipse(x,y-1,4,6);
        }
    }

    void identify()
    {
        for (int p=0; p<(int)std::size(presets); ++p)
        {
            bool match=true;
            for (int i=1; i<bypass; ++i)
                if (std::abs(knobs[i].getValue()-presets[p].values[i-1])>.051) match=false;
            if (match)
            {
                current=p;
                patch.setButtonText(presets[p].name);
                return;
            }
        }
        patch.setButtonText("Custom");
    }
    void loadPatch(int index)
    {
        const int n=(int)std::size(presets);
        current=(index+n)%n;
        const auto& p=presets[current];
        for (int i=1; i<bypass; ++i) write(i,p.values[i-1]);
        identify();
    }
    void menu()
    {
        PopupMenu list;
        int id=1;
        for (auto& p:presets)
            list.addItem(id++,p.name,true,patch.getButtonText()==p.name);
        list.showMenuAsync(PopupMenu::Options().withTargetComponent(&patch),
            [self=SafePointer<Panel>(this)](int index){ if (self && index>0) self->loadPatch(index-1); });
    }
public:
    Panel(Bindings params,std::atomic<float>& meter,std::function<void(bool)> expand)
        : activity(meter),bindings(params)
    {
        setSize(panelWidth,panelHeight);
        setOpaque(true);
        for (int i=0; i<bypass; ++i)
        {
            auto& k=knobs[i];
            k.index=i;
            k.setName(definitions[i].name);
            k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            k.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            const int x=i<frost ? 106+174*(i%3) : 644+(i%2)*132;
            const int y=i<frost ? 241+144*(i/3) : 241+164*((i-frost)/2);
            k.setBounds(x-60,y-60,120,120);
            addAndMakeVisible(k);
            sliders[i]=std::make_unique<SliderParameterAttachment>(*params[i],k);
            k.setDoubleClickReturnValue(true,definitions[i].initial);
            k.onValueChange=[this]{ identify(); repaint(); };
        }
        auto button=[&](Key& k,String title,int x,int y,int w,int h)
        {
            k.setName(title);
            k.setButtonText(title);
            k.setBounds(x,y,w,h);
            addAndMakeVisible(k);
        };
        button(previous,"<",127,135,38,36);
        button(next,">",395,135,38,36);
        button(patch,"Preset",165,135,230,36);
        previous.onClick=[this]{ loadPatch(current-1); };
        next.onClick=[this]{ loadPatch(current+1); };
        patch.onClick=[this]{ menu(); };
        identify();
        for (int i=0; i<3; ++i)
        {
            button(quality[i],String(qualities[i]).toUpperCase(),39+55*i,685,55,38);
            quality[i].onClick=[this,i]{ os->setValueAsCompleteGesture((float)i); };
        }
        os=std::make_unique<ParameterAttachment>(*params[oversampling],[this](float v)
        {
            for (int i=0; i<3; ++i) quality[i].setToggleState(i==roundToInt(v),dontSendNotification);
        });
        os->sendInitialUpdate();
        foot.setBounds(228,654,104,104);
        addAndMakeVisible(foot);
        power=std::make_unique<ButtonParameterAttachment>(*params[bypass],foot);
        foot.onStateChange=[this]{ repaint(); };
        button(reset,"RESET FX",627,685,166,38);
        reset.onClick=[this]{ for (int i=frost; i<bypass; ++i) write(i,0); };
        button(unleash,"UNLEASH  >",356,685,165,38);
        unleash.setClickingTogglesState(true);
        unleash.onClick=[this,expand]
        {
            const bool on=unleash.getToggleState();
            unleash.setButtonText(on ? "<  CLOSE" : "UNLEASH  >");
            reset.setVisible(on);
            for (int i=frost; i<bypass; ++i) knobs[i].setVisible(on);
            setSize(panelWidth+(on ? extensionWidth : 0),panelHeight);
            expand(on);
            repaint();
        };
        reset.setVisible(false);
        for (int i=frost; i<bypass; ++i) knobs[i].setVisible(false);
        activity.store(0);
        startTimerHz(30);
    }
    ~Panel() override { stopTimer(); }

    void paint(Graphics& g) override
    {
        g.fillAll(Colours::black);
        const bool open=unleash.getToggleState();
        auto enclosure=[&](int left,int w)
        {
            ColourGradient grad(Colour(0xff303033),left+20.f,0,Colour(0xff181719),left+w-42.f,760,false);
            grad.addColour(.32,Colour(0xff1b1b1e));
            grad.addColour(.74,Colour(0xff121214));
            g.setGradientFill(grad);
            g.fillRoundedRectangle(float(left+2),2,float(w-4),816,18);
            g.setColour(Colour(0xff58575b));
            g.drawRoundedRectangle(float(left+3),3,float(w-6),814,16,2);
            g.setColour(orange.withAlpha(.7f));
            g.drawRoundedRectangle(float(left+12),12,float(w-24),796,10,1.4f);
            for (int x:{left+30,left+w-30}) for (int y:{31,789})
            {
                Graphics::ScopedSaveState save(g);
                g.addTransform(AffineTransform::translation((float)x,(float)y));
                g.setColour(Colours::black);
                disc(g,9);
                g.setGradientFill(metal(8));
                disc(g,7);
                g.setColour(ink);
                g.drawLine(-4,3,4,-3,2);
            }
        };
        enclosure(0,panelWidth);
        if (open)
        {
            enclosure(panelWidth,extensionWidth);
            g.setColour(orange);
            g.setFont(Font(FontOptions("Bahnschrift",42,Font::bold)).withExtraKerningFactor(.055f));
            g.drawText("UNLEASH",570,57,280,56,Justification::centred);
            label(g,"EXTREME FX",710,133,230,16);
            for (int i=frost; i<bypass; ++i)
                label(g,String(knobs[i].getValue(),1)+"%",knobs[i].getBounds().getCentreX(),
                      knobs[i].getBottom()+21,116,16,muted);
        }
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.setOpacity(1);
        g.drawImage(art.logo,Rectangle<float>(89,16,382,117));
        for (int side:{-1,1})
        {
            g.setColour(orange);
            for (int i=-1; i<=1; ++i)
                g.fillRect(280+(side<0 ? -239 : 167)+7*std::abs(i),152+i*5,72-14*std::abs(i),2);
        }
        constexpr const char* names[]={"LEVEL","HIGH","DIST","LOW","MIDDLE","MID FREQ",
                                       "FROST","SWARM","WAR","NECRO","FEEDBACK","BUNKER"};
        for (int i=0; i<(open ? bypass : frost); ++i)
            label(g,names[i],knobs[i].getBounds().getCentreX(),knobs[i].getBottom()-1,130,20,orange);
        stage(g);
        const bool on=!foot.getToggleState();
        if (on)
        {
            g.setGradientFill(ColourGradient(Colour(0xfffc3305),280,636,Colour(0x00ff2700),311,636,true));
            g.fillEllipse(249,605,62,62);
        }
        g.setColour(Colours::black);
        g.fillEllipse(268,624,24,24);
        g.setGradientFill(ColourGradient(on ? pearl : Colour(0xff665052),277,632,
                                         on ? Colour(0xffff2700) : ink,283,642,true));
        g.fillEllipse(271,627,18,18);
        label(g,"OVERSAMPLING",121,668,174,15,orange);
        int active=0;
        for (int i=frost; i<bypass; ++i) if (amount(i)>0) ++active;
        label(g,active ? String(active)+" FX ACTIVE" : "EXTREME FX",439,668,166,15,orange);
        label(g,"MELANCHOLY DOLPHIN",280,783,410,15,muted);
    }
};
}
std::unique_ptr<juce::Component> makePanel(Bindings params,std::atomic<float>& activity,
                                           std::function<void(bool)> expand)
{
    return std::make_unique<Panel>(params,activity,std::move(expand));
}
}
