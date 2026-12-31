#include "PluginEditor.h"

namespace {
const juce::Colour panel(0xff171a1e), black(0xff080a0c), trim(0xff737b82), green(0xffb9d58c), lcd(0xff91b58a);
}
PichonH3500AudioProcessorEditor::PichonH3500AudioProcessorEditor(PichonH3500AudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(1120, 590);
    auto addKnob = [this](juce::Slider& s, const juce::String& n) { setupKnob(s, n); };
    addKnob(mix,"WET MIX"); addKnob(mod,"MOD DEPTH"); addKnob(rate,"MOD RATE");
    addKnob(delay,"DELAY ms"); addKnob(feedback,"FEEDBACK"); addKnob(decay,"HALL DECAY"); addKnob(width,"STEREO WIDTH");
    aMix=std::make_unique<Attachment>(p.parameters,"mix",mix);
    aMod=std::make_unique<Attachment>(p.parameters,"detune",mod);
    aRate=std::make_unique<Attachment>(p.parameters,"rate",rate);
    aDelay=std::make_unique<Attachment>(p.parameters,"delay",delay);
    aFeedback=std::make_unique<Attachment>(p.parameters,"feedback",feedback);
    aDecay=std::make_unique<Attachment>(p.parameters,"decay",decay);
    aWidth=std::make_unique<Attachment>(p.parameters,"width",width);
    addAndMakeVisible(loadButton); addAndMakeVisible(bypass); addAndMakeVisible(statusLabel);
    statusLabel.setColour(juce::Label::textColourId, lcd); statusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(soft1); addAndMakeVisible(soft2); addAndMakeVisible(soft3); addAndMakeVisible(soft4);
    auto bindSoft = [this](juce::TextButton& b, const juce::String& s, int index) { addAndMakeVisible(b); b.onClick=[this,s,index]{processor.parameters.getParameter("mode")->setValueNotifyingHost((float)index/3.0f);chooseFunction(s);}; };
    bindSoft(soft1,"PITCH / MODULATION",0); bindSoft(soft2,"STEREO CHORUS",1); bindSoft(soft3,"STEREO DELAY",2); bindSoft(soft4,"HALL REVERB",3);
    for (int i=0;i<4;++i) { addAndMakeVisible(programButtons[i]); programButtons[i].onClick=[this,i]{selectedProgram=i+1;status="PROGRAM "+juce::String(selectedProgram)+" SELECTED";repaint();}; }
    loadButton.onClick=[this]{
        chooser=std::make_unique<juce::FileChooser>("Select the folder containing the eight H3500 ROM images",juce::File{},"");
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectDirectories,[this](const juce::FileChooser& fc){auto f=fc.getResult();if(f.isDirectory()){status=processor.loadRomFolder(f);statusLabel.setText(status,juce::dontSendNotification);}repaint();});
    };
    aBypass=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters,"bypass",bypass);
    const char* names[]={"PITCH / MODULATION","STEREO CHORUS","STEREO DELAY","HALL REVERB"};
    selectedFunction=names[juce::jlimit(0,3,(int)*p.parameters.getRawParameterValue("mode"))];
    statusLabel.setText(status,juce::dontSendNotification);
}
void PichonH3500AudioProcessorEditor::setupKnob(juce::Slider& s,const juce::String& name){
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,74,19); s.setName(name);
    s.setColour(juce::Slider::rotarySliderFillColourId,green); s.setColour(juce::Slider::thumbColourId,juce::Colour(0xffe2e4d8));
    s.setColour(juce::Slider::textBoxTextColourId,juce::Colour(0xffe0e3e6)); s.setColour(juce::Slider::textBoxBackgroundColourId,black); addAndMakeVisible(s);
}
void PichonH3500AudioProcessorEditor::chooseFunction(const juce::String& s){selectedFunction=s;status="FUNCTION: "+s;statusLabel.setText(status,juce::dontSendNotification);repaint();}
void PichonH3500AudioProcessorEditor::resized(){
    loadButton.setBounds(46,500,170,32); bypass.setBounds(235,501,100,28); statusLabel.setBounds(355,501,700,28);
    juce::TextButton* soft[]={&soft1,&soft2,&soft3,&soft4}; for(int i=0;i<4;++i)soft[i]->setBounds(260+i*78,230,66,30);
    for(int i=0;i<4;++i)programButtons[i].setBounds(808+(i%2)*48,125+(i/2)*43,38,32);
    juce::Slider* ss[]={&mix,&mod,&rate,&delay,&feedback,&decay,&width};
    for(int i=0;i<7;++i)ss[i]->setBounds(42+i*148,350,132,130);
}
void PichonH3500AudioProcessorEditor::paint(juce::Graphics& g){
    g.fillAll(panel); auto rack=getLocalBounds().toFloat().reduced(16.0f,15.0f);
    g.setColour(black);g.fillRoundedRectangle(rack,9.0f);g.setColour(juce::Colour(0xff9aa1a7));g.drawRoundedRectangle(rack,9.0f,2.0f);
    g.setColour(juce::Colour(0xffd6d8dc));g.setFont(juce::Font(22.0f,juce::Font::bold));g.drawText("PICHON RACK",42,27,280,28,juce::Justification::left);g.drawText("MODEL H3500",820,27,240,28,juce::Justification::right);
    g.setColour(juce::Colour(0xff343a40));g.drawLine(38,65,1080,65,1.2f);
    // Input/output LED ladders
    for(int m=0;m<2;++m){int x=58+m*25;for(int i=0;i<12;++i){g.setColour(i>9?juce::Colour(0xffd9ad42):juce::Colour(0xff9acb4a));g.fillRoundedRectangle((float)x,(float)(100+i*10),13,6,1.5f);}}
    g.setColour(green);g.setFont(11.0f);g.drawText("INPUT",43,230,42,15,juce::Justification::centred);g.drawText("OUTPUT",43,245,42,15,juce::Justification::centred);
    // LCD panel
    g.setColour(juce::Colour(0xff252b30));g.fillRoundedRectangle(juce::Rectangle<float>(145,88,555,116),5.0f);g.setColour(trim);g.drawRoundedRectangle(juce::Rectangle<float>(145,88,555,116),5.0f,1.3f);
    g.setColour(juce::Colour(0xff050b09));g.fillRoundedRectangle(juce::Rectangle<float>(162,101,520,86),3.0f);g.setColour(juce::Colour(0xff375b43));g.drawRoundedRectangle(juce::Rectangle<float>(162,101,520,86),3.0f,1.0f);
    g.setColour(lcd);g.setFont(juce::Font("Menlo",16.0f,juce::Font::plain));g.drawText("PICHON H3500     PROGRAM "+juce::String(selectedProgram),178,111,480,22,juce::Justification::left);
    g.setFont(juce::Font("Menlo",13.0f,juce::Font::plain));g.drawText(selectedFunction,178,139,480,20,juce::Justification::left);g.setFont(juce::Font("Menlo",11.0f,juce::Font::plain));g.drawText(status.substring(0,75),178,162,490,18,juce::Justification::left);
    // Soft-key legends and control area
    g.setColour(juce::Colour(0xffaeb6bd));g.setFont(11.0f);g.drawText("FUNCTION SELECT",275,213,180,15,juce::Justification::centred);g.drawText("PROGRAM",795,95,120,16,juce::Justification::centred);
    // Encoder graphic
    g.setColour(juce::Colour(0xff090a0c));g.fillEllipse(715,112,76,76);g.setColour(trim);g.drawEllipse(715,112,76,76,2.0f);g.setColour(juce::Colour(0xffd0d3d6));g.drawLine(753,120,753,135,3.0f);g.setColour(juce::Colour(0xffaeb6bd));g.setFont(10.0f);g.drawText("VALUE",720,192,68,14,juce::Justification::centred);
    // Numeric keypad and red power-style accent
    for(int i=0;i<12;++i){int x=900+(i%3)*42,y=96+(i/3)*34;g.setColour(juce::Colour(0xffdeded8));g.fillRoundedRectangle((float)x,(float)y,30,25,3.0f);g.setColour(juce::Colour(0xff22252a));g.setFont(11.0f);g.drawText(i==11?juce::String("ENT"):i==10?juce::String("0"):i==9?juce::String("."):juce::String(i+1),x,y+2,30,20,juce::Justification::centred);}
    g.setColour(juce::Colour(0xffd94b40));g.fillRoundedRectangle(1035,220,28,26,4.0f);g.setColour(juce::Colour(0xffe2e4e8));g.setFont(10.0f);g.drawText("POWER",1023,250,52,14,juce::Justification::centred);
    g.setColour(juce::Colour(0xff3b4147));g.drawLine(38,300,1080,300,1.0f);g.setColour(green);g.setFont(13.0f);g.drawText("DSP PARAMETERS",43,312,220,20,juce::Justification::left);
    const char* knobNames[]={"MIX","DEPTH","RATE","DELAY ms","FEEDBACK","HALL DECAY","WIDTH"};
    g.setColour(juce::Colour(0xffd6d8dc));g.setFont(12.0f);for(int i=0;i<7;++i)g.drawText(knobNames[i],42+i*148,334,132,15,juce::Justification::centred);
    g.setColour(juce::Colour(0xff777f87));g.setFont(10.0f);g.drawText("INDEPENDENT STEREO DSP ENGINE  |  ROM CHECK VALIDATES FILES ONLY",350,548,700,14,juce::Justification::centredRight);
}
