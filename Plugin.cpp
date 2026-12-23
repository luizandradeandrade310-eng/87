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
 void prepareToPlay(double s,int) override {sr=s; ring.assign(65536,0); history.assign(2048,0); pos=hp=count=0; phase=0; ratio=target=1;}
 void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout& l) const override {return l.getMainInputChannelSet()==juce::AudioChannelSet::mono() && l.getMainOutputChannelSet()==juce::AudioChannelSet::mono();}
 void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override {
  juce::ScopedNoDenormals guard;
  auto* x=b.getWritePointer(0);
  for(int i=0;i<b.getNumSamples();++i){
   float in=x[i]; history[hp]=in; hp=(hp+1)&2047;
   if(++count>=512){count=0; detect();}
   float speed=*params.getRawParameterValue("speed");
   // Speed is a normalized response control; high values converge faster.
   const float tau=0.001f+0.15f*(1.0f-speed)*(1.0f-speed);
   ratio+=(target-ratio)*(1.0f-std::exp(-1.0f/(float(sr)*tau)));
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
 juce::AudioProcessorEditor* createEditor() override;
 juce::AudioProcessorValueTreeState& state(){return params;}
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
class DragonEditor final : public juce::AudioProcessorEditor {
 using SliderAttachment=juce::AudioProcessorValueTreeState::SliderAttachment;
 using ComboAttachment=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
 juce::Slider amount, speed;
 juce::ComboBox key, scale;
 std::unique_ptr<SliderAttachment> a,b;
 std::unique_ptr<ComboAttachment> c,d;
public:
 explicit DragonEditor(Dragon& p):AudioProcessorEditor(p) {
  for(auto* k:{&amount,&speed}) {
   addAndMakeVisible(k); k->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
   k->setTextBoxStyle(juce::Slider::TextBoxBelow,false,70,22);
   k->setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff63f5a0));
   k->setColour(juce::Slider::rotarySliderOutlineColourId,juce::Colour(0xff34443e));
   k->setColour(juce::Slider::textBoxTextColourId,juce::Colours::white);
   k->setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
  }
  for(auto* k:{&key,&scale}) {addAndMakeVisible(k);k->setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff182720)); k->setColour(juce::ComboBox::textColourId,juce::Colours::white);}
  int i=1; for(auto n:{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}) key.addItem(n,i++);
  scale.addItem("Chromatic",1);scale.addItem("Major",2);scale.addItem("Minor",3);
  a=std::make_unique<SliderAttachment>(p.state(),"amount",amount);
  b=std::make_unique<SliderAttachment>(p.state(),"speed",speed);
  c=std::make_unique<ComboAttachment>(p.state(),"key",key);
  d=std::make_unique<ComboAttachment>(p.state(),"scale",scale);
  setSize(660,360);
 }
 void paint(juce::Graphics& g) override {
  g.fillAll(juce::Colour(0xff101816));
  g.setColour(juce::Colour(0xff1c2c25));g.fillRoundedRectangle(12,12,636,62,12);
  g.setColour(juce::Colour(0xff63f5a0));g.setFont(juce::Font(27.0f,juce::Font::bold));g.drawText("DRAGON TUNE",28,16,300,38,juce::Justification::left);
  g.setFont(12.0f);g.drawText("VOCAL PITCH CORRECTION  /  EXPERIMENTAL",29,51,390,16,juce::Justification::left);
  g.setColour(juce::Colour(0xff23392e));g.fillRoundedRectangle(420,90,220,250,12);
  juce::Path dragon;
  dragon.startNewSubPath(450,220);dragon.lineTo(478,165);dragon.lineTo(466,130);dragon.lineTo(510,160);dragon.lineTo(549,133);dragon.lineTo(541,167);dragon.lineTo(602,188);dragon.lineTo(579,207);dragon.lineTo(548,202);dragon.lineTo(568,225);dragon.lineTo(530,218);dragon.lineTo(502,267);dragon.lineTo(500,229);dragon.lineTo(475,250);dragon.closeSubPath();
  g.setColour(juce::Colour(0xff63f5a0));g.strokePath(dragon,juce::PathStrokeType(3));
  g.fillEllipse(540,176,8,5);
  g.setColour(juce::Colours::white);g.setFont(15.0f);
  g.drawText("CORRECTION",30,94,150,24,juce::Justification::centred);
  g.drawText("SPEED",205,94,150,24,juce::Justification::centred);
  g.drawText("KEY",32,245,150,20,juce::Justification::left);
  g.drawText("SCALE",207,245,150,20,juce::Justification::left);
 }
 void resized() override {amount.setBounds(30,120,150,115);speed.setBounds(205,120,150,115);key.setBounds(32,273,150,32);scale.setBounds(207,273,150,32);}
};
juce::AudioProcessorEditor* Dragon::createEditor(){return new DragonEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Dragon();}
