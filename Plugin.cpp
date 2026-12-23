#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>
#include <array>
class Dragon final : public juce::AudioProcessor {
public:
 Dragon(): AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::mono(),true).withOutput("Output",juce::AudioChannelSet::mono(),true)), params(*this,nullptr,"STATE",layout()) {}
 static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
  juce::AudioProcessorValueTreeState::ParameterLayout p;
  p.add(std::make_unique<juce::AudioParameterFloat>("amount","Correction",0.f,1.f,1.f));
  p.add(std::make_unique<juce::AudioParameterFloat>("speed","Speed",0.01f,1.f,0.4f));
  p.add(std::make_unique<juce::AudioParameterChoice>("key","Key",juce::StringArray{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},0));
  p.add(std::make_unique<juce::AudioParameterChoice>("scale","Scale",juce::StringArray{"Chromatic","Major","Minor"},0));
  return p;
 }
 const juce::String getName() const override {return "Dragon Tune";}
 void prepareToPlay(double s,int) override {sr=s; ring.assign(65536,0); history.assign(2048,0); pos=hp=count=0; phase=0; ratio=1;}
 void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout& l) const override {return l.getMainInputChannelSet()==juce::AudioChannelSet::mono() && l.getMainOutputChannelSet()==juce::AudioChannelSet::mono();}
 void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override {
  juce::ScopedNoDenormals guard;
  auto* x=b.getWritePointer(0);
  for(int i=0;i<b.getNumSamples();++i){
   float in=x[i]; history[hp]=in; hp=(hp+1)&2047;
   if(++count>=512){count=0; detect();}
   float speed=*params.getRawParameterValue("speed");
   ratio+= (target-ratio)*speed*0.02f;
   ring[pos]=in;
   // Two crossfaded variable-delay taps; delay slope controls pitch.
   float p2=phase+0.5f; if(p2>=1) p2-=1;
   auto tap=[&](float p){float d=64.f+p*2048.f; float t=float(pos)-d; while(t<0)t+=65536.f; int a=int(t); float f=t-a; return ring[a]*(1-f)+ring[(a+1)&65535]*f;};
   float w=0.5f-0.5f*std::cos(6.2831853f*phase);
   x[i]=w*tap(phase)+(1-w)*tap(p2);
   phase+=(1-ratio)/2048.f; phase-=std::floor(phase);
   pos=(pos+1)&65535;
  }
 }
 void detect(){
  int lo=juce::jmax(2,int(sr/1000)),hi=juce::jmin(1023,int(sr/65));
  float best=0; int lag=0;
  for(int d=lo;d<=hi;++d){
   float a=0,c=0,e=0;
   for(int j=0;j<512;j+=2){float u=history[(hp-1-j)&2047],v=history[(hp-1-j-d)&2047]; a+=u*v;c+=u*u;e+=v*v;}
   float score=a/std::sqrt(c*e+1e-12f);
   if(score>best*1.04f){best=score;lag=d;}
  }
  if(!lag || best<0.75f){target=1;return;}
  float midi=69+12*std::log2(float(sr)/lag/440.f);
  int key=int(*params.getRawParameterValue("key")), scale=int(*params.getRawParameterValue("scale"));
  int major[]={0,2,4,5,7,9,11}, minor[]={0,2,3,5,7,8,10};
  float nearest=100; int note=0;
  for(int n=int(midi)-12;n<=int(midi)+12;++n){
   int pc=(n-key+120)%12; bool ok=scale==0;
   for(int k=0;k<7 && scale!=0;++k) if(pc==(scale==1?major[k]:minor[k]))ok=true;
   if(ok && std::abs(n-midi)<nearest){nearest=std::abs(n-midi);note=n;}
  }
  target=std::pow(2.f,(note-midi)*(*params.getRawParameterValue("amount"))/12.f);
 }
 bool hasEditor() const override{return true;}
 juce::AudioProcessorEditor* createEditor() override{return new juce::GenericAudioProcessorEditor(*this);}
 double getTailLengthSeconds() const override{return 0.1;}
 bool acceptsMidi() const override{return false;} bool producesMidi() const override{return false;}
 int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;}
 void setCurrentProgram(int) override{} const juce::String getProgramName(int) override{return {};}
 void changeProgramName(int,const juce::String&) override{}
 void getStateInformation(juce::MemoryBlock& b) override{auto s=params.copyState(); if(auto x=s.createXml()) copyXmlToBinary(*x,b);}
 void setStateInformation(const void* d,int n) override{if(auto x=getXmlFromBinary(d,n)) params.replaceState(juce::ValueTree::fromXml(*x));}
private:
 juce::AudioProcessorValueTreeState params;
 std::vector<float> ring,history; double sr=44100; int pos=0,hp=0,count=0; float phase=0,ratio=1,target=1;
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Dragon();}
