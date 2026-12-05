#include "fsm.h"
namespace pdcl {
const char* name(State x) { static const char* a[]={"IDLE","PRECHECK","WAIT_HOOK","WAIT_CAP","WAIT_RING","WAIT_TWIST","FAULT_LATCHED","REVIEW_PENDING","END"}; return a[uint8_t(x)]; }
const char* name(Key x) { static const char* a[]={"start","reset","hook","cap","ring","twist","fault","help","continue","ambiguous"}; return a[uint8_t(x)]; }
const char* name(Result x) { static const char* a[]={"accepted","duplicate_ignored","wrong_order","ambiguous","fault_injected","blocked","decision_recorded","precheck_rejected","ended","aborted","ignored"}; return a[uint8_t(x)]; }
const char* name(Outcome x) { return x==Outcome::none ? nullptr : x==Outcome::normal_events_complete ? "normal_events_complete" : "fault_response_complete"; }
const char* name(Decision x) { return x==Decision::none ? nullptr : x==Decision::help ? "help" : "continue"; }
Event Fsm::reduce(uint16_t mask, bool baseline, uint32_t now) {
  mask &= ALL_KEYS;
  Event e; e.inputs=mask; e.before=s_.state;
  if (!mask) return e;
  if (mask & keyBit(Key::RESET)) {
    if (s_.session && s_.state!=State::END) {
      ++s_.seq; e.emitted=true; e.key=Key::RESET; e.result=Result::aborted;
      e.elapsed=uint32_t(now-s_.startedAt); e.data=s_; e.data.state=State::IDLE;
    }
    s_=Snapshot{}; return e;
  }
  if (s_.state==State::END) return e;
  if (s_.state==State::IDLE) {
    if (mask!=keyBit(Key::START)||!baseline) return e;
    s_=Snapshot{}; s_.session=++sessions_; s_.startedAt=now; s_.state=State::WAIT_HOOK;
    s_.seq=1; e.emitted=true; e.key=Key::START; e.result=Result::accepted; e.data=s_; return e;
  }
  e.emitted=true; ++s_.seq;
  const bool multiple=(mask & (mask-1))!=0;
  for (uint8_t i=0;i<9;++i) if(mask&(1u<<i)){ e.key=Key(i); break; }
  e.result=Result::ignored;
  auto latch=[&](Result reason){
    if(!s_.fault){s_.firstFault=reason;s_.faultSeq=s_.seq;}
    s_.fault=true; s_.state=State::FAULT_LATCHED; s_.outcome=Outcome::none; e.result=reason;
  };
  const bool reviewedFault=s_.state==State::REVIEW_PENDING && s_.outcome==Outcome::fault_response_complete;
  if (reviewedFault) {
    if(mask==keyBit(Key::START)){s_.state=State::END;e.result=Result::ended;}
    else e.result=Result::blocked;
  } else if(s_.state==State::FAULT_LATCHED) {
    if(!multiple && (e.key==Key::HELP || e.key==Key::CONTINUE)) {
      if(s_.decision==Decision::none){s_.decision=e.key==Key::HELP?Decision::help:Decision::proceed;s_.decisionSeq=s_.seq;s_.decisionElapsed=uint32_t(now-s_.startedAt);}
      e.result=Result::decision_recorded;
      if(e.key==Key::HELP){s_.state=State::REVIEW_PENDING;s_.outcome=Outcome::fault_response_complete;}
    } else e.result=Result::blocked;
  } else if(mask & keyBit(Key::FAULT)) { e.key=Key::FAULT; latch(Result::fault_injected);
  } else if(s_.state==State::PRECHECK && (mask & keyBit(Key::START))) {
    // V1.1: START+operation cannot accept precheck or advance progress.
    if(multiple || !baseline) e.result=Result::precheck_rejected;
    else {s_.state=State::WAIT_HOOK;e.result=Result::accepted;}
  } else if(multiple) {e.key=Key::COUNT; latch(Result::ambiguous);
  } else if(s_.state==State::REVIEW_PENDING) {
    if(e.key==Key::START){s_.state=State::END;e.result=Result::ended;}
    else e.result=Result::ignored;
  } else if(e.key>=Key::HOOK && e.key<=Key::TWIST) {
    const uint8_t step=uint8_t(e.key)-uint8_t(Key::HOOK);
    if(step<s_.progress) e.result=Result::duplicate_ignored;
    else if(s_.state!=State::PRECHECK && step==s_.progress) {
      ++s_.progress;e.result=Result::accepted;
      if(s_.progress==4){s_.state=State::REVIEW_PENDING;s_.outcome=Outcome::normal_events_complete;}
      else s_.state=State(uint8_t(State::WAIT_HOOK)+s_.progress);
    } else latch(Result::wrong_order);
  }
  e.elapsed=uint32_t(now-s_.startedAt); e.data=s_; return e;
}
uint16_t Inputs::scan(uint16_t lows, uint32_t now) {
  uint16_t edges=0; bool released=(lows==0);
  for(uint8_t i=0;i<9;++i){
    bool low=(lows&(1u<<i))!=0;
    if(low!=raw_[i]){raw_[i]=low;changed_[i]=now;}
    if(uint32_t(now-changed_[i])<30) released=false;
    if(uint32_t(now-changed_[i])>=30 && stable_[i]!=raw_[i]){
      stable_[i]=raw_[i]; if(stable_[i]) edges|=1u<<i;
    }
    if(stable_[i]) released=false;
  }
  if(!ready_){if(released)ready_=true;return 0;}
  return edges;
}
bool Inputs::baseline(uint16_t lows) const {
  if(lows & ~keyBit(Key::START)) return false;
  for(uint8_t i=1;i<9;++i) if(raw_[i]||stable_[i]) return false;
  return true;
}
}
