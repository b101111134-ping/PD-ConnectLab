#include "../firmware/fsm.h"
#include <assert.h>
#include <stdio.h>
using namespace pdcl;
int checks=0;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} } while(0)
int main(){
 Fsm f; uint32_t t=100; auto press=[&](Key k){return f.reduce(keyBit(k),true,t+=100);};
 CHECK(!press(Key::HOOK).emitted); CHECK(f.snapshot().session==0);
 CHECK(!f.reduce(keyBit(Key::START)|keyBit(Key::HOOK),true,t).emitted);
 auto e=press(Key::START); CHECK(e.data.seq==1); CHECK(e.data.state==State::PRECHECK);
 e=f.reduce(keyBit(Key::START),false,t);CHECK(e.result==Result::precheck_rejected);
 e=f.reduce(keyBit(Key::START)|keyBit(Key::CAP),true,t);CHECK(e.result==Result::precheck_rejected);
 CHECK(f.snapshot().state==State::PRECHECK);
 press(Key::START);CHECK(f.snapshot().state==State::WAIT_HOOK);
 press(Key::HOOK);CHECK(f.snapshot().progress==1);
 e=press(Key::HOOK);CHECK(e.result==Result::duplicate_ignored);CHECK(e.data.progress==1);
 press(Key::CAP);CHECK(f.snapshot().progress==2);press(Key::RING);CHECK(f.snapshot().progress==3);
 press(Key::TWIST);CHECK(f.snapshot().outcome==Outcome::normal_events_complete);
 press(Key::FAULT);CHECK(f.snapshot().fault);CHECK(f.snapshot().outcome==Outcome::none);
 const auto faultSeq=f.snapshot().faultSeq;
 press(Key::CONTINUE);CHECK(f.snapshot().decision==Decision::proceed);
 e=press(Key::TWIST);CHECK(e.result==Result::blocked);CHECK(e.data.progress==4);
 press(Key::HELP);CHECK(f.snapshot().outcome==Outcome::fault_response_complete);
 press(Key::CONTINUE);press(Key::HELP);CHECK(f.snapshot().decision==Decision::proceed);CHECK(f.snapshot().faultSeq==faultSeq);
 press(Key::START);CHECK(f.snapshot().state==State::END);
 CHECK(!press(Key::FAULT).emitted);CHECK(f.snapshot().state==State::END);
 CHECK(!press(Key::RESET).emitted);CHECK(f.snapshot().session==0);
 press(Key::START);CHECK(f.snapshot().session==2);press(Key::START);
 e=f.reduce(keyBit(Key::FAULT)|keyBit(Key::HOOK),true,t);CHECK(e.result==Result::fault_injected);CHECK(e.data.progress==0);
 e=press(Key::RESET);CHECK(e.result==Result::aborted);CHECK(e.data.session==2);CHECK(e.data.fault);CHECK(f.snapshot().session==0);
 press(Key::START);press(Key::START);
 e=f.reduce(keyBit(Key::HOOK)|keyBit(Key::CAP),true,t);CHECK(e.result==Result::ambiguous);CHECK(e.key==Key::COUNT);
 press(Key::RESET);press(Key::START);e=press(Key::TWIST);CHECK(e.result==Result::wrong_order);
 press(Key::RESET);press(Key::START);press(Key::START);e=press(Key::TWIST);CHECK(e.data.firstFault==Result::wrong_order);
 e=f.reduce(keyBit(Key::RESET)|keyBit(Key::FAULT)|keyBit(Key::HOOK),true,t);CHECK(e.result==Result::aborted);CHECK(f.snapshot().state==State::IDLE);
 Fsm roll;roll.reduce(keyBit(Key::START),true,0xfffffff0u);e=roll.reduce(keyBit(Key::START),true,20);CHECK(e.elapsed==36);
 Inputs in;CHECK(in.scan(keyBit(Key::HOOK),0)==0);CHECK(in.scan(keyBit(Key::HOOK),100)==0);CHECK(!in.ready());
 in.scan(0,101);in.scan(0,131);CHECK(in.ready());CHECK(in.scan(keyBit(Key::HOOK),140)==0);CHECK(in.scan(0,145)==0);
 CHECK(in.scan(keyBit(Key::HOOK),150)==0);CHECK(in.scan(keyBit(Key::HOOK),180)==keyBit(Key::HOOK));CHECK(in.scan(keyBit(Key::HOOK),1000)==0);
 CHECK(!in.baseline(keyBit(Key::START)));in.disarm();in.scan(0,1010);in.scan(0,1040);CHECK(in.ready());CHECK(in.baseline(keyBit(Key::START)));
 printf("PASS: %d C++ FSM/input assertions (unit; platform recorded separately)\n",checks);return 0;
}
