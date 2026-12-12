#pragma once

namespace keyflow {
enum class PauseReason { None, Editor, OwnTarget, Activation };
inline PauseReason pauseReasonFor(int mode,bool compact,bool ownForeground,bool ownTarget,bool activationHeld) {
    if(mode>=2 && ownTarget) return PauseReason::OwnTarget;
    if(ownForeground && !(compact && mode>=2)) return PauseReason::Editor;
    if(activationHeld) return PauseReason::Activation;
    return PauseReason::None;
}
}
