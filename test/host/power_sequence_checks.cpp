#include "../../src/power_sequence.h"

#include <cassert>

int main() {
    PowerSequence sequence;
    sequence.start(100);
    assert(sequence.update(200, true, 0) == PowerSequence::Waiting);
    assert(sequence.update(250, true, PowerSequence::AllReady) == PowerSequence::Ready);
    sequence.start(300);
    assert(sequence.update(301, false, PowerSequence::AllReady) == PowerSequence::Cancelled);
    sequence.start(400);
    assert(sequence.update(3400, true, 0) == PowerSequence::Cancelled);
}
