#pragma once

#include <string_view>

namespace remote_desktop::core {

enum class SessionState {
  kIdle,
  kAwaitingHostApproval,
  kNegotiating,
  kConnected,
  kReconnecting,
  kClosing,
  kClosed,
  kFailed,
};

enum class SessionEvent {
  kRequest,
  kApprove,
  kReject,
  kNegotiationSucceeded,
  kNegotiationFailed,
  kConnectionLost,
  kConnectionRestored,
  kDisconnect,
  kTeardownComplete,
  kFatalError,
};

enum class TransitionError {
  kNone,
  kInvalidEventForState,
};

[[nodiscard]] constexpr std::string_view ToString(SessionState state) noexcept {
  switch (state) {
    case SessionState::kIdle: return "idle";
    case SessionState::kAwaitingHostApproval: return "awaiting_host_approval";
    case SessionState::kNegotiating: return "negotiating";
    case SessionState::kConnected: return "connected";
    case SessionState::kReconnecting: return "reconnecting";
    case SessionState::kClosing: return "closing";
    case SessionState::kClosed: return "closed";
    case SessionState::kFailed: return "failed";
  }
  return "unknown";
}

// Pure session lifecycle state. Side effects (capture, transport, input injection)
// are owned by the session coordinator and must follow successful transitions.
class SessionStateMachine final {
 public:
  [[nodiscard]] SessionState state() const noexcept { return state_; }
  [[nodiscard]] TransitionError Apply(SessionEvent event) noexcept;

 private:
  SessionState state_ = SessionState::kIdle;
  bool failed_while_closing_ = false;
};

}  // namespace remote_desktop::core
