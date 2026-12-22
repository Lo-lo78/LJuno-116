// Test-only subset, for offline DSP rendering. Never linked into the VST3.
#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <map>
#include <utility>
namespace juce {
template<typename T> struct AudioBuffer {
 std::vector<std::vector<T>> channels;
 AudioBuffer(int ch,int n):channels(ch,std::vector<T>(n)){}
 int getNumChannels()const{return int(channels.size());}
 int getNumSamples()const{return int(channels[0].size());}
 T* getWritePointer(int ch){return channels[ch].data();}
 void clear(){for(auto& channel:channels)std::fill(channel.begin(),channel.end(),T{});}
};
struct AudioProcessorValueTreeState {
 std::map<std::string,std::atomic<float>> values;
 std::atomic<float>* getRawParameterValue(const char* id){auto f=values.find(id);return f==values.end()?nullptr:&f->second;}
 void set(const char* id,float x){values[id].store(x);}
};
struct MidiMessage {
 int status=0,ch=1,a=0,b=0;
 static MidiMessage noteOn(int ch,int note,uint8 vel){return {0x90,ch,note,vel};}
 static MidiMessage noteOn(int ch,int note,float vel){return noteOn(ch,note,static_cast<uint8>(std::clamp(int(vel*127.f+.5f),0,127)));}
 static MidiMessage noteOff(int ch,int note){return {0x80,ch,note,0};}
 static MidiMessage controllerEvent(int ch,int cc,int val){return {0xb0,ch,cc,val};}
 static MidiMessage allNotesOff(int ch){return controllerEvent(ch,123,0);}
 bool isNoteOn()const{return status==0x90&&b>0;}
 bool isNoteOff()const{return status==0x80||(status==0x90&&b==0);}
 bool isNoteOnOrOff()const{return status==0x90||status==0x80;}
 bool isForChannel(int channel)const{return ch==channel;}
 bool isController()const{return status==0xb0;}
 bool isAllNotesOff()const{return isController()&&a==123;}
 bool isAllSoundOff()const{return isController()&&a==120;}
 bool isAftertouch()const{return status==0xa0;}
 bool isChannelPressure()const{return status==0xd0;}
 bool isPitchWheel()const{return status==0xe0;}
 int getNoteNumber()const{return a;}
 int getChannel()const{return ch;}
 int getControllerNumber()const{return a;}
 int getControllerValue()const{return b;}
 int getAfterTouchValue()const{return b;}
 int getChannelPressureValue()const{return a;}
 int getPitchWheelValue()const{return a+(b<<7);}
 uint8 getVelocity()const{return static_cast<uint8>(b);}
 float getFloatVelocity()const{return b/127.f;}
};
struct MidiBuffer {
 struct Event {MidiMessage message;int samplePosition; MidiMessage getMessage()const{return message;}};
 std::vector<Event> events;
 void clear(){events.clear();}
 auto begin()const{return events.begin();}
 auto end()const{return events.end();}
 void addEvent(const MidiMessage& msg,int pos){auto it=std::upper_bound(events.begin(),events.end(),pos,[](int n,const Event&e){return n<e.samplePosition;});events.insert(it,{msg,pos});}
};
}
