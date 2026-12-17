// Signal.h
// A three-aspect colour light signal. Each signal stands at the entrance
// of one block and tells a train whether it may enter that block.
#pragma once

#include <string>

namespace sim {

// The three colours ("aspects") a signal can show.
enum class Aspect { Red, Yellow, Green };

std::string aspectName(Aspect a);   // "RED", "YELLOW", "GREEN"
char aspectLetter(Aspect a);        // 'R', 'Y', 'G'

class Signal {
public:
    explicit Signal(int protectsBlock);

    int protectsBlock() const { return protectsBlock_; }
    Aspect aspect() const { return aspect_; }
    void setAspect(Aspect a) { aspect_ = a; }

    // The signalling rule, kept as a pure function so it is easy to test.
    //   nextBlockClear  - is the block this signal protects reported clear?
    //   blockAfterClear - is the block after that one reported clear?
    // RED    : the protected block is not clear (stop).
    // YELLOW : the protected block is clear, the one after is not (caution).
    // GREEN  : both are clear (proceed).
    static Aspect decide(bool nextBlockClear, bool blockAfterClear);

private:
    int protectsBlock_;
    Aspect aspect_ = Aspect::Red;   // start at the safe state
};

}  // namespace sim
