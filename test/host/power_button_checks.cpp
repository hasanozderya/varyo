#include "../../src/power_button.h"

#include <cassert>
#include <cstdint>

int main() {
    PowerButton button;
    assert(!button.update(0, false));
    assert(!button.update(50, false));
    assert(!button.update(100, true));
    assert(!button.update(150, true));
    assert(!button.update(3149, true));
    assert(!button.update(3150, true));
    assert(!button.update(3160, false));
    assert(button.update(3210, false));
    assert(!button.update(3250, false));

    PowerButton exactThreeSecondPress;
    exactThreeSecondPress.update(0, false);
    exactThreeSecondPress.update(50, false);
    exactThreeSecondPress.update(100, true);
    exactThreeSecondPress.update(150, true);
    exactThreeSecondPress.update(3099, true);
    exactThreeSecondPress.update(3100, false);
    assert(!exactThreeSecondPress.update(3149, false));
    assert(exactThreeSecondPress.update(3150, false));

    PowerButton heldAtBoot;
    heldAtBoot.update(0, true);
    heldAtBoot.update(5000, true);
    heldAtBoot.update(5010, false);
    assert(!heldAtBoot.update(5060, false));

    PowerButton shortPress;
    shortPress.update(0, false);
    shortPress.update(50, false);
    shortPress.update(100, true);
    shortPress.update(150, true);
    shortPress.update(1000, false);
    assert(!shortPress.update(1050, false));
}
