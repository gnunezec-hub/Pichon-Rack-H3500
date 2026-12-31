#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <array>
#include <cstdint>

namespace {
struct RomSpec { const char* name; size_t bytes; uint32_t crc; };
constexpr std::array<RomSpec,8> kRoms {{
 {"OPSYS_2.17_ROM1.U53",65536,0x6255d577},{"H3500_1.0_ROM2.U252",262144,0x2e8cbb2a},
 {"215031-A_5D00_ROM3-22.U253",262144,0x93cb49d4},{"215033-A_A500_ROM4.U251",131072,0xff83faca},
 {"PROMSL1A.U113",32,0x4685a4a5},{"PROMSL1B.U114",32,0xb0afd675},{"PROMSL2A.U123",32,0x72023f23},{"PROMSL3A.U133",32,0x499d9c67}}};
uint32_t crc32(const void* data,size_t n){auto*p=(const uint8_t*)data;uint32_t c=0xffffffffu;for(size_t i=0;i<n;++i){c^=p[i];for(int b=0;b<8;++b)c=(c>>1)^(0xedb88320u&(0u-(c&1u)));}return ~c;}
}
PichonH3500AudioProcessor::PichonH3500AudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
: AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
#else
:
#endif
parameters(*this,nullptr,"H3500_PARAMS",{
 std::make_unique<juce::AudioParameterFloat>("mix","Wet Mix",0.f,1.f,0.45f),
 std::make_unique<juce::AudioParameterFloat>("detune","Mod Depth",0.f,1.f,0.22f),
 std::make_unique<juce::AudioParameterFloat>("rate","Mod Rate",0.05f,4.f,0.35f),
 std::make_unique<juce::AudioParameterFloat>("delay","Delay Time",40.f,900.f,360.f),
 std::make_unique<juce::AudioParameterFloat>("feedback","Feedback",0.f,0.85f,0.28f),
 std::make_unique<juce::AudioParameterFloat>("decay","Hall Decay",0.2f,8.f,2.8f),
 std::make_unique<juce::AudioParameterFloat>("width","Stereo Width",0.f,2.f,1.25f),
 std::make_unique<juce::AudioParameterChoice>("mode","Effect",juce::StringArray{"Pitch","Chorus","Delay","Hall"},0),
 std::make_unique<juce::AudioParameterBool>("bypass","Bypass",false)}) {}
void PichonH3500AudioProcessor::prepareToPlay(double sr,int){sampleRate=sr; for(auto&d:chorus)d.init((size_t)(sr*0.08)+8);for(auto&d:echo)d.init((size_t)(sr*1.2)+8);for(auto&side:comb)for(auto&d:side)d.init((size_t)(sr*0.12)+8);for(auto&d:allpass)d.init((size_t)(sr*0.04)+8);for(auto&d:pitch)d.init((size_t)(sr*0.08)+8);pitchPhase[0]=pitchPhase[1]=0.0;lfoPhase=0;}
void PichonH3500AudioProcessor::releaseResources(){}
#ifndef JucePlugin_PreferredChannelConfigurations
bool PichonH3500AudioProcessor::isBusesLayoutSupported(const BusesLayout& l)const{return l.getMainInputChannelSet()==l.getMainOutputChannelSet()&&(l.getMainOutputChannelSet()==juce::AudioChannelSet::mono()||l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo());}
#endif
void PichonH3500AudioProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){juce::ScopedNoDenormals guard;auto n=b.getNumSamples();auto chs=b.getNumChannels();if(chs==0)return; if(*parameters.getRawParameterValue("bypass")>0.5f)return;
 const float wet=*parameters.getRawParameterValue("mix"),depth=*parameters.getRawParameterValue("detune"),rate=*parameters.getRawParameterValue("rate"),delayMs=*parameters.getRawParameterValue("delay"),fb=*parameters.getRawParameterValue("feedback"),decay=*parameters.getRawParameterValue("decay"),width=*parameters.getRawParameterValue("width");
 const int mode=(int)*parameters.getRawParameterValue("mode");const double grain=sampleRate*0.03;const size_t echoD=(size_t)(sampleRate*delayMs/1000.0);
 for(int i=0;i<n;++i){float in[2]={b.getSample(0,i),chs>1?b.getSample(1,i):b.getSample(0,i)};float out[2];
  for(int c=0;c<2;++c){float dry=in[c];float phase=(float)(2.0*juce::MathConstants<double>::pi*lfoPhase+(c?0.9:0.0));size_t cd=(size_t)(sampleRate*(0.012+0.008*depth*(0.5+0.5*std::sin(phase))));float mod=chorus[c].read(cd);chorus[c].write(dry+mod*0.12f);
   const double ratio=std::pow(2.0,(c==0?1.0:-1.0)*30.0*depth/1200.0);float shifted=0.f;
   for(int t=0;t<2;++t){double ph=pitchPhase[c]+0.5*t;ph-=std::floor(ph);const double d=2.0+ph*grain;const size_t di=(size_t)d;const float fr=(float)(d-(double)di);const float s=pitch[(size_t)c].read(di)*(1.f-fr)+pitch[(size_t)c].read(di+1)*fr;const float w=(float)std::sin(juce::MathConstants<double>::pi*ph);shifted+=s*w*w;}
   pitch[(size_t)c].write(dry);pitchPhase[c]+=(1.0-ratio)/grain;pitchPhase[c]-=std::floor(pitchPhase[c]);
   float e=echo[c].read(echoD);echo[c].write(dry+e*fb);
   float rev=dry;const int lengths[4]={149,211,263,293};for(int k=0;k<4;++k){size_t d=(size_t)(lengths[k]*sampleRate/44100.0);float z=comb[k][c].read(d);const float g=std::pow(10.0f,-3.0f*(float)d/(float)(sampleRate*decay));comb[k][c].write(dry*std::sqrt(1.0f-g*g)+z*g);rev+=z*0.22f;}size_t ap=(size_t)(37*sampleRate/44100.0);float av=allpass[c].read(ap);float apout=-rev*0.5f+av;allpass[c].write(rev+apout*0.5f);rev=apout;
   const float fx=mode==0?shifted:mode==1?mod:mode==2?e:rev*0.6f;out[c]=dry*(1.f-wet)+fx*wet;
  }
  lfoPhase+=rate/sampleRate;if(lfoPhase>=1.0)lfoPhase-=1.0;
  float mid=(out[0]+out[1])*0.5f,side=(out[0]-out[1])*0.5f*width;b.setSample(0,i,juce::jlimit(-1.5f,1.5f,mid+side));if(chs>1)b.setSample(1,i,juce::jlimit(-1.5f,1.5f,mid-side));
 }
 for(int c=getTotalNumInputChannels();c<getTotalNumOutputChannels();++c)b.clear(c,0,n);
}
juce::AudioProcessorEditor* PichonH3500AudioProcessor::createEditor(){return new PichonH3500AudioProcessorEditor(*this);}bool PichonH3500AudioProcessor::hasEditor()const{return true;}const juce::String PichonH3500AudioProcessor::getName()const{return JucePlugin_Name;}bool PichonH3500AudioProcessor::acceptsMidi()const{return false;}bool PichonH3500AudioProcessor::producesMidi()const{return false;}bool PichonH3500AudioProcessor::isMidiEffect()const{return false;}double PichonH3500AudioProcessor::getTailLengthSeconds()const{return 8.0;}int PichonH3500AudioProcessor::getNumPrograms(){return 1;}int PichonH3500AudioProcessor::getCurrentProgram(){return 0;}void PichonH3500AudioProcessor::setCurrentProgram(int){}const juce::String PichonH3500AudioProcessor::getProgramName(int){return "H3500 Stereo FX";}void PichonH3500AudioProcessor::changeProgramName(int,const juce::String&){}
void PichonH3500AudioProcessor::getStateInformation(juce::MemoryBlock&d){auto s=parameters.copyState();std::unique_ptr<juce::XmlElement>x(s.createXml());copyXmlToBinary(*x,d);}void PichonH3500AudioProcessor::setStateInformation(const void*d,int n){std::unique_ptr<juce::XmlElement>x(getXmlFromBinary(d,n));if(x&&x->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*x));}
juce::String PichonH3500AudioProcessor::loadRomFolder(const juce::File& folder){juce::String r;int ok=0;for(auto&s:kRoms){auto f=folder.getChildFile(s.name);if(!f.existsAsFile()){r<<"MISSING: "<<s.name<<"\n";continue;}juce::MemoryBlock m;if(!f.loadFileAsData(m)){r<<"READ ERROR: "<<s.name<<"\n";continue;}if(m.getSize()!=s.bytes){r<<"SIZE ERROR: "<<s.name<<"\n";continue;}if(crc32(m.getData(),m.getSize())!=s.crc){r<<"CRC ERROR: "<<s.name<<"\n";continue;}++ok;r<<"OK: "<<s.name<<"\n";}romFolder=folder;romStatus="ROM CHECK: "+juce::String(ok)+"/8 verified (validation only; ROM code is not executed)\n\n"+r;return romStatus;}juce::String PichonH3500AudioProcessor::getRomStatus()const{return romStatus;}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new PichonH3500AudioProcessor();}
