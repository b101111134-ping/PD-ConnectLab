#pragma once
#include <stdint.h>
namespace pdcl {
enum class State : uint8_t { IDLE, PRECHECK, WAIT_HOOK, WAIT_CAP, WAIT_RING, WAIT_TWIST, FAULT_LATCHED, REVIEW_PENDING, END };
enum class Key : uint8_t { START, RESET, HOOK, CAP, RING, TWIST, FAULT, HELP, CONTINUE, COUNT };
enum class Result : uint8_t { accepted, duplicate_ignored, wrong_order, ambiguous, fault_injected, blocked, decision_recorded, precheck_rejected, ended, aborted, ignored };
enum class Outcome : uint8_t { none, normal_events_complete, fault_response_complete };
enum class Decision : uint8_t { none, help, proceed };
constexpr uint16_t keyBit(Key k) { return uint16_t(1u << uint8_t(k)); }
constexpr uint16_t ALL_KEYS = (1u << uint8_t(Key::COUNT)) - 1;
struct Snapshot {
  State state = State::IDLE;
  uint32_t session = 0, seq = 0, startedAt = 0;
  uint8_t progress = 0;
  uint32_t controlRevision = 0;
  char lastCommandId[37] = {};
  bool fault = false;
  Result firstFault = Result::ignored;
  uint32_t faultSeq = 0;
  Decision decision = Decision::none;
  uint32_t decisionSeq = 0, decisionElapsed = 0;
  Outcome outcome = Outcome::none;
};
struct Event {
  bool emitted = false;
  uint16_t inputs = 0;
  State before = State::IDLE;
  Key key = Key::START;
  Result result = Result::ignored;
  uint32_t elapsed = 0;
  Snapshot data;
};
class Fsm {
  Snapshot s_;
  uint32_t sessions_ = 0, revision_ = 0;
public:
  const Snapshot& snapshot() const { return s_; }
  void markControl(const char* id=nullptr) { s_.controlRevision=++revision_; for(uint8_t i=0;i<37;++i)s_.lastCommandId[i]=0; if(id)for(uint8_t i=0;i<36&&id[i];++i)s_.lastCommandId[i]=id[i]; }
  Event reduce(uint16_t pressed, bool baselineReleased, uint32_t now);
};
const char* name(State); const char* name(Key); const char* name(Result);
const char* name(Outcome); const char* name(Decision);
// Same debouncer is used by the firmware and host tests. Startup and reset
// require all keys to be stably released; a held LOW is never an event.
class Inputs {
  bool raw_[9] = {}, stable_[9] = {};
  uint32_t changed_[9] = {};
  bool ready_ = false;
public:
  uint16_t scan(uint16_t lows, uint32_t now);
  bool baseline(uint16_t lows) const;
  bool ready() const { return ready_; }
  void disarm() { ready_ = false; }
};
}
