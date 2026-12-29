#include "core/session_state.h"

namespace remote_desktop::core {

TransitionError SessionStateMachine::Apply(SessionEvent event) noexcept {
  switch (state_) {
    case SessionState::kIdle:
      if (event == SessionEvent::kRequest) {
        state_ = SessionState::kAwaitingHostApproval;
        return TransitionError::kNone;
      }
      break;

    case SessionState::kAwaitingHostApproval:
      if (event == SessionEvent::kApprove) {
        state_ = SessionState::kNegotiating;
        return TransitionError::kNone;
      }
      if (event == SessionEvent::kReject || event == SessionEvent::kDisconnect) {
        state_ = SessionState::kClosing;
        return TransitionError::kNone;
      }
      if (event == SessionEvent::kFatalError) {
        failed_while_closing_ = true;
        state_ = SessionState::kClosing;
        return TransitionError::kNone;
      }
      break;

    case SessionState::kNegotiating:
      if (event == SessionEvent::kNegotiationSucceeded) {
        state_ = SessionState::kConnected;
        return TransitionError::kNone;
      }
      if (event == SessionEvent::kNegotiationFailed || event == SessionEvent::kFatalError) {
        failed_while_closing_ = true;
        state_ = SessionState::kClosing;
        return TransitionError::kNone;
      }
      if (event == SessionEvent::kDisconnect) {
        state_ = SessionState::kClosing;
        return TransitionError::kNone;
      }
      break;

    case SessionState::kConnected:
      if (event == SessionEvent::kConnectionLost) {
        state_ = SessionState::kReconnecting;
        return TransitionError::kNone;
      }
      if (event == SessionEvent::kDisconnect || event == SessionEvent::kFatalError) {
        failed_while_closing_ = event == SessionEvent::kFatalError;
        state_ = SessionState::kClosing;
        return TransitionError::kNone;
      }
      break;

    case SessionState::kReconnecting:
      if (event == SessionEvent::kConnectionRestored) {
        state_ = SessionState::kConnected;
        return TransitionError::kNone;
      }
      if (event == SessionEvent::kDisconnect || event == SessionEvent::kFatalError) {
        failed_while_closing_ = event == SessionEvent::kFatalError;
        state_ = SessionState::kClosing;
        return TransitionError::kNone;
      }
      break;

    case SessionState::kClosing:
      if (event == SessionEvent::kTeardownComplete) {
        state_ = failed_while_closing_ ? SessionState::kFailed : SessionState::kClosed;
        return TransitionError::kNone;
      }
      break;

    case SessionState::kClosed:
    case SessionState::kFailed:
      break;
  }
  return TransitionError::kInvalidEventForState;
}

}  // namespace remote_desktop::core
