#include <cassert>
#include <cstdio>
#include <vector>
#include "UI/Motion.hpp"

using namespace OneScreen;
namespace M = UI::Motion;
int main()
{
    assert(M::Ease(0, 64, 0, 8) == 0);
    assert(M::Ease(0, 64, 4, 8) == 48);
    assert(M::Ease(64, 0, 4, 8) == 16);
    assert(M::Ease(-10, 20, 8, 8) == 20);
    assert(M::Ease(10, 20, 99, 8) == 20);
    assert(M::Ease(10, 20, 0, 0) == 20);
    for (int direction : {-1, 1})
    {
        int prev = 0;
        for (unsigned i = 0; i <= 24; ++i)
        {
            int n = M::Ease(0, direction * 500, i, 24);
            assert(direction * n >= direction * prev && direction * n <= 500);
            prev = n;
        }
        assert(prev == direction * 500);
    }
    Settings settings;
    SetSettings(settings);
    const auto screen = M::Screen::Party;
    const UI::Rect a{10, 20, 30, 40}, b{90, 100, 50, 40};
    M::Begin(screen, true);
    assert(M::Cursor(screen, a).x == a.x);
    assert(M::Gauge(screen, 0, 100, 100, 7) == 100);
    assert(M::Cursor(screen, b).x == a.x);
    assert(M::Gauge(screen, 0, 0, 100, 7) == 100);
    M::End();
    for (unsigned i = 1; i <= 24; ++i)
    {
        M::Begin(screen);
        assert(M::Active(screen)); // includes the last exact-target redraw
        const auto r = M::Cursor(screen, b);
        assert(r.x == M::Ease(a.x, b.x, i, 8));
        assert(r.y == M::Ease(a.y, b.y, i, 8));
        assert(r.w == b.w);
        assert(M::Gauge(screen, 0, 0, 100, 7) == M::Ease(100, 0, i, 24));
        M::End();
    }
    M::Begin(screen);
    assert(!M::Active(screen));
    M::Gauge(screen, 0, 100, 100, 7); // heal, then retarget while moving
    M::End(); M::Begin(screen);
    const int displayed = M::Gauge(screen, 0, 100, 100, 7);
    assert(displayed > 0 && displayed < 100);
    assert(M::Gauge(screen, 0, 50, 100, 7) == displayed);
    assert(M::Gauge(screen, 1, 20, 100, 8) == 20);
    assert(M::Gauge(screen, 0, 30, 100, 9) == 30); // replacement snaps
    M::Cursor(screen, a);
    M::End();
    // A busy OSD view lock cannot lose the exact final target redraw.
    for (unsigned i = 0; i < M::CursorFrames; ++i)
    {
        M::Begin(screen);
        M::End(false);
    }
    M::Begin(screen);
    assert(M::Active(screen));
    M::End();
    settings.uiMotion = false; SetSettings(settings);
    M::Begin(screen);
    assert(M::Active(screen)); // disabling an in-flight frame must redraw
    assert(M::Cursor(screen, b).x == b.x);
    assert(M::Gauge(screen, 0, 99, 100, 9) == 99);
    M::End(); M::Begin(screen);
    assert(!M::Active(screen));
    M::End();
    assert(M::Cursor(screen, a).x == a.x); // standalone/battle stays static
    // Damage survives skipped view locks, includes old and final cursor
    // footprints, and keeps gauge bars separate from the cursor union.
    settings.uiMotion = true; SetSettings(settings);
    const UI::Rect footprint{8, 18, 18, 17}, bar{200, 40, 48, 9};
    M::Begin(screen, true);
    M::Cursor(screen, a); M::CursorBounds(screen, footprint);
    M::Gauge(screen, 0, 100, 100, 7, bar);
    M::End(); M::Begin(screen);
    M::Cursor(screen, b); M::CursorBounds(screen, footprint);
    M::Gauge(screen, 0, 0, 100, 7, bar); M::End();
    for (unsigned i = 0; i < M::GaugeFrames; ++i)
    { M::Begin(screen); M::End(false); }
    M::Begin(screen);
    const UI::Rect damage = M::Damage(screen, 0);
    assert(damage.x == footprint.x && damage.y == footprint.y);
    assert(damage.Right() == footprint.Right() + b.x - a.x);
    assert(damage.Bottom() == footprint.Bottom() + b.y - a.y);
    assert(M::Damage(screen, 1).x == bar.x && M::Damage(screen, 1).w == bar.w);
    assert(M::Damage(screen, 1).y == bar.y && M::Damage(screen, 1).h == bar.h);
    M::End(); M::Begin(screen);
    assert(!M::Active(screen) && M::Damage(screen, 0).Empty()); M::End();
    // A full mode change that omits animated elements must cancel them.
    M::Begin(screen);
    M::Cursor(screen, a); M::CursorBounds(screen, footprint);
    M::Gauge(screen, 0, 100, 100, 7, bar); M::End();
    M::Begin(screen);
    M::FullBegin(screen); M::FullEnd(screen); M::End();
    M::Begin(screen); assert(!M::Active(screen)); M::End();
    // No partial canvas can widen its writes, including a rotated surface.
    for (int direction : {-1, 1})
    {
        std::vector<UI::u8> pixels(20 * 16 * 4, 0xCD);
        UI::Surface surface{pixels.data() + (direction < 0 ? 15 * 4 : 0), 16 * 4, direction * 4,
                            UI::PixelFormat::RGBA8, 20, 16};
        UI::Layer layer;
        assert(layer.Setup(surface, UI::Rect{2, 3, 12, 10}, 0, pixels.data(), pixels.size()));
        const auto before = pixels;
        const UI::Rect dirty{5, 6, 3, 2};
        UI::Canvas canvas = layer.Begin(dirty);
        canvas.SetClip(UI::Rect{0, 0, 400, 240}); canvas.ResetClip();
        canvas.FillRect(UI::Rect{0, 0, 400, 240}, UI::Rgb(1, 2, 3));
        UI::Canvas whole(layer.Pixels(), 2, 3);
        for (int y = 3; y < 13; ++y)
            for (int x = 2; x < 14; ++x)
            {
                const auto &s = layer.Pixels();
                const size_t at = (size_t)(s.origin + (x - 2) * s.stepX + (y - 3) * s.stepY - pixels.data());
                if (x >= 5 && x < 8 && y >= 6 && y < 8)
                {
                    UI::Color c{}; assert(whole.GetPixel(x, y, c));
                    assert(c.r == 1 && c.g == 2 && c.b == 3);
                }
                else for (unsigned k = 0; k < 4; ++k) assert(pixels[at + k] == before[at + k]);
            }
    }
    std::vector<std::string> warnings;
    assert(ParseSettings("[display]\nui_motion = off\n", warnings).uiMotion == false);
    assert(warnings.empty());
    assert(ParseSettings(DefaultSettingsText(), warnings).uiMotion);
    ParseSettings("ui_motion = maybe\n", warnings);
    assert(warnings.size() == 1);
    std::puts("motion_test: all passed");
}
