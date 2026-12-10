#include <string>

#include "doctest.h"
#include "../source/Input.h"
#include "../source/PicoRam.h"

//Holds the left button for the given number of updates, `ticks` 60 Hz steps apart. Returns the update numbers
//(0 = the press itself) at which btnp(0) was true.
static std::string btnpEvents(Input* input, int updates, int ticks) {
    std::string events;
    for (int u = 0; u < updates; u++) {
        input->SetState(u == 0 ? 1 : 0, 1, ticks);
        if (input->btnp(0)) {
            events += std::to_string(u) + ",";
        }
    }
    return events;
}

TEST_CASE("btnp auto-repeat") {
    PicoRam picoRam;
    picoRam.Reset();
    Input input(&picoRam);

    SUBCASE("30 fps cart: repeats after 15 updates, then every 4") {
        CHECK_EQ(btnpEvents(&input, 28, 2), "0,15,19,23,27,");
    }
    SUBCASE("60 fps cart: the delay and interval are double") {
        CHECK_EQ(btnpEvents(&input, 70, 1), "0,30,38,46,54,62,");
    }
    SUBCASE("a press shorter than the delay fires once") {
        CHECK_EQ(btnpEvents(&input, 29, 1), "0,");
        input.SetState(0, 0, 1);
        CHECK_EQ(btnpEvents(&input, 14, 2), "0,");
    }
    SUBCASE("a second read in the same step does not advance the repeat") {
        std::string events;
        for (int u = 0; u < 70; u++) {
            input.SetState(u == 0 ? 1 : 0, 1, 1);
            if (input.btnp(0)) {
                events += std::to_string(u) + ",";
            }
            input.SetState(0, 1, 0);
        }
        CHECK_EQ(events, "0,30,38,46,54,62,");
    }
    SUBCASE("releasing the button restarts the delay") {
        CHECK_EQ(btnpEvents(&input, 20, 1), "0,");
        input.SetState(0, 0, 1);
        CHECK_EQ(btnpEvents(&input, 31, 1), "0,30,");
    }
    SUBCASE("0x5f5c = 255 turns the repeat off") {
        picoRam.hwState.btnpRepeatDelay = 255;
        CHECK_EQ(btnpEvents(&input, 70, 1), "0,");
    }
    SUBCASE("poked delay and interval are used") {
        picoRam.hwState.btnpRepeatDelay = 5;
        picoRam.hwState.btnpRepeatInterval = 10;
        CHECK_EQ(btnpEvents(&input, 45, 2), "0,5,15,25,35,");
    }
}
