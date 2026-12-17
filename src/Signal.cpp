#include "Signal.h"

namespace sim {

std::string aspectName(Aspect a) {
    switch (a) {
        case Aspect::Red:    return "RED";
        case Aspect::Yellow: return "YELLOW";
        case Aspect::Green:  return "GREEN";
    }
    return "RED";  // unreachable, but RED is the safe answer
}

char aspectLetter(Aspect a) {
    return aspectName(a)[0];
}

Signal::Signal(int protectsBlock) : protectsBlock_(protectsBlock) {}

Aspect Signal::decide(bool nextBlockClear, bool blockAfterClear) {
    if (!nextBlockClear) return Aspect::Red;
    if (!blockAfterClear) return Aspect::Yellow;
    return Aspect::Green;
}

}  // namespace sim
