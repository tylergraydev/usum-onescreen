// Host tests for the menu flag hold (Includes/FlagHold.hpp) that AutoPanel
// uses to ignore short blips both ways. Build and run: make -C tests.

#include "FlagHold.hpp"

#include <cstdio>

using namespace OneScreen;

static int s_failures = 0;

#define CHECK(cond) \
    do { if (!(cond)) { std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); s_failures++; } } while (0)

static void TestLoadingBlip(void)
{
    FlagHold hold;
    CHECK(!hold.Read(true));
    CHECK(!hold.Read(true));
    CHECK(!hold.Read(false));
    CHECK(hold.count == 0 && !hold.on);
}

static void TestHeldFlag(void)
{
    FlagHold hold;
    for (int i = 1; i <= FlagHold::Frames; i++)
    {
        CHECK(hold.Read(true) == (i == FlagHold::Frames));
        CHECK(hold.count == (i == FlagHold::Frames ? 0 : i));
    }
    for (int i = 0; i < 1000; i++)
        CHECK(hold.Read(true));
    CHECK(hold.count == 0 && hold.on);

    for (int i = 0; i < 3; i++)
        CHECK(hold.Read(false));
    CHECK(hold.count == 3 && hold.on);
    CHECK(hold.Read(true));
    CHECK(hold.count == 0 && hold.on);

    for (int i = 1; i < FlagHold::Frames; i++)
        CHECK(hold.Read(false));
    CHECK(hold.count == FlagHold::Frames - 1 && hold.on);
    CHECK(hold.Read(true));
    CHECK(hold.count == 0 && hold.on);

    for (int i = 1; i <= FlagHold::Frames; i++)
    {
        CHECK(hold.Read(false) == (i < FlagHold::Frames));
        CHECK(hold.count == (i == FlagHold::Frames ? 0 : i));
    }
    CHECK(!hold.Read(false));
    CHECK(hold.count == 0 && !hold.on);
}

static void TestInterruptedOpening(void)
{
    FlagHold hold;
    for (int i = 1; i < FlagHold::Frames; i++)
        CHECK(!hold.Read(true));
    CHECK(!hold.Read(false));
    CHECK(hold.count == 0 && !hold.on);
    for (int i = 1; i < FlagHold::Frames; i++)
        CHECK(!hold.Read(true));
    CHECK(hold.Read(true));
}

static void TestReset(void)
{
    FlagHold hold;
    CHECK(!hold.Read(true));
    hold.Reset();
    CHECK(hold.count == 0 && !hold.on);
    for (int i = 1; i < FlagHold::Frames; i++)
        CHECK(!hold.Read(true));
    CHECK(hold.Read(true));
    CHECK(hold.Read(false));
    CHECK(hold.count == 1 && hold.on);
    hold.Reset();
    CHECK(hold.count == 0 && !hold.on);
    for (int i = 1; i < FlagHold::Frames; i++)
        CHECK(!hold.Read(true));
    CHECK(hold.Read(true));
}

int main()
{
    TestLoadingBlip();
    TestHeldFlag();
    TestInterruptedOpening();
    TestReset();
    if (s_failures == 0)
        std::printf("flag_hold_test: all passed\n");
    return s_failures == 0 ? 0 : 1;
}
