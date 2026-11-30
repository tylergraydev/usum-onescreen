#pragma once

// Omega Ruby's X-menu flag at 0x66F9CC has a ~2-frame blip of 1 while the
// field loads after Continue and a ~3-frame dip to 0 when returning from
// Party to the open X menu. Both are ignored; opening and closing take
// effect Frames reads late. No CTRPF dependency, so tests/ can build it
// on the PC. Keep counting across scenes: the flag stays 1 in DllBag and
// the menu is still open on returning to the field.

namespace OneScreen
{
    struct FlagHold
    {
        static const int Frames = 10;

        int count = 0;
        bool on = false;

        // One read per frame. Count consecutive reads that disagree with on;
        // flip after Frames reads, and clear the count on agreement or a flip.
        bool Read(bool raw)
        {
            if (raw == on)
                count = 0;
            else if (++count >= Frames)
            {
                on = !on;
                count = 0;
            }
            return on;
        }

        void Reset(void)
        {
            count = 0;
            on = false;
        }
    };
}
