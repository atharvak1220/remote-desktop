#include "core/session_state.h"

#include <cstdlib>
#include <iostream>
#include <string_view>

using remote_desktop::core::SessionEvent;
using remote_desktop::core::SessionState;
using remote_desktop::core::SessionStateMachine;
using remote_desktop::core::TransitionError;

namespace {

void Check(bool condition, std::string_view message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(EXIT_FAILURE);
  }
}

void Apply(SessionStateMachine& machine, SessionEvent event, SessionState expected) {
  Check(machine.Apply(event) == TransitionError::kNone, "expected valid transition");
  Check(machine.state() == expected, "transition reached unexpected state");
}

void TestApprovedSessionLifecycle() {
  SessionStateMachine machine;
  Apply(machine, SessionEvent::kRequest, SessionState::kAwaitingHostApproval);
  Apply(machine, SessionEvent::kApprove, SessionState::kNegotiating);
  Apply(machine, SessionEvent::kNegotiationSucceeded, SessionState::kConnected);
  Apply(machine, SessionEvent::kDisconnect, SessionState::kClosing);
  Apply(machine, SessionEvent::kTeardownComplete, SessionState::kClosed);
}

void TestHostRejectionClosesWithoutNegotiation() {
  SessionStateMachine machine;
  Apply(machine, SessionEvent::kRequest, SessionState::kAwaitingHostApproval);
  Apply(machine, SessionEvent::kReject, SessionState::kClosing);
  Apply(machine, SessionEvent::kTeardownComplete, SessionState::kClosed);
}

void TestReconnectCanRestoreSession() {
  SessionStateMachine machine;
  Apply(machine, SessionEvent::kRequest, SessionState::kAwaitingHostApproval);
  Apply(machine, SessionEvent::kApprove, SessionState::kNegotiating);
  Apply(machine, SessionEvent::kNegotiationSucceeded, SessionState::kConnected);
  Apply(machine, SessionEvent::kConnectionLost, SessionState::kReconnecting);
  Apply(machine, SessionEvent::kConnectionRestored, SessionState::kConnected);
}

void TestNegotiationFailureIsTerminal() {
  SessionStateMachine machine;
  Apply(machine, SessionEvent::kRequest, SessionState::kAwaitingHostApproval);
  Apply(machine, SessionEvent::kApprove, SessionState::kNegotiating);
  Apply(machine, SessionEvent::kNegotiationFailed, SessionState::kClosing);
  Apply(machine, SessionEvent::kTeardownComplete, SessionState::kFailed);
  Check(machine.Apply(SessionEvent::kRequest) == TransitionError::kInvalidEventForState,
        "failed session cannot be reused");
}

void TestFatalErrorRequiresTeardown() {
  SessionStateMachine machine;
  Apply(machine, SessionEvent::kRequest, SessionState::kAwaitingHostApproval);
  Apply(machine, SessionEvent::kApprove, SessionState::kNegotiating);
  Apply(machine, SessionEvent::kNegotiationSucceeded, SessionState::kConnected);
  Apply(machine, SessionEvent::kFatalError, SessionState::kClosing);
  Apply(machine, SessionEvent::kTeardownComplete, SessionState::kFailed);
}

void TestInvalidEventsDoNotChangeState() {
  SessionStateMachine machine;
  Check(machine.Apply(SessionEvent::kApprove) == TransitionError::kInvalidEventForState,
        "approval before request is invalid");
  Check(machine.state() == SessionState::kIdle, "invalid event preserves state");
  Check(machine.Apply(SessionEvent::kTeardownComplete) == TransitionError::kInvalidEventForState,
        "teardown completion before close is invalid");
  Check(machine.state() == SessionState::kIdle, "invalid teardown preserves state");
}

}  // namespace

int main() {
  TestApprovedSessionLifecycle();
  TestHostRejectionClosesWithoutNegotiation();
  TestReconnectCanRestoreSession();
  TestNegotiationFailureIsTerminal();
  TestFatalErrorRequiresTeardown();
  TestInvalidEventsDoNotChangeState();
  std::cout << "All session state tests passed.\n";
}
