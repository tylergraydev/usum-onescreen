#pragma once
#include <algorithm>
#include <vector>
#include "UI/Motion.hpp"
#include "hires_screen_smoke.hpp"

// Exercise real renderer call sites, not just the interpolation helper.
template<class Draw>
bool MotionRenderSmoke(OneScreen::UI::Motion::Screen screen, Draw draw)
{
    using namespace OneScreen;
    namespace M = UI::Motion;
    const Settings saved = GetSettings();
    Settings settings = saved;
    settings.uiMotion = false;
    SetSettings(settings);
    std::vector<UI::u8> pixels(UI::ScreenW * UI::ScreenH * 4);
    UI::Surface surface{pixels.data(), 4, UI::ScreenW * 4, UI::PixelFormat::RGBA8, UI::ScreenW, UI::ScreenH};
    const UI::Rect area{0, 0, UI::ScreenW, UI::ScreenH};
    UI::Layer layer;
    bool ok = layer.Setup(surface, area, 0, pixels.data(), pixels.size());
    const auto render = [&](bool target, bool changed)
    {
        M::Render(screen, layer, changed, [&](UI::Canvas &canvas) { draw(canvas, target); });
    };
    M::Begin(screen, true); render(true, true); M::End();
    const auto expected = pixels;
    settings.uiMotion = true; SetSettings(settings);
    M::Begin(screen, true); render(false, true); M::End();
    M::Begin(screen); render(true, true); M::End();
    ok = ok && pixels != expected; // first changed frame still at old position/value
    bool partial = false;
    for (unsigned i = 0; i < M::GaugeFrames; ++i)
    {
        M::Begin(screen);
        if (i == 2) { M::End(false); continue; } // busy view lock: accumulate damage
        UI::Rect damage[7];
        for (unsigned r = 0; r < 7; ++r) damage[r] = M::Damage(screen, r);
        const auto before = pixels;
        int drawnArea = 0;
        M::Render(screen, layer, false, [&](UI::Canvas &canvas) {
            partial = true;
            const UI::Rect clip = canvas.GetClip();
            drawnArea += clip.w * clip.h;
            ok = ok && clip.w * clip.h < UI::ScreenW * UI::ScreenH / 3;
            // Screen routines can narrow/reset their clips but cannot escape
            // the dirty sub-surface, including X menu's backdrop ResetClip.
            canvas.ResetClip();
            draw(canvas, true);
        });
        ok = ok && drawnArea < UI::ScreenW * UI::ScreenH / 3;
        // Pixel writes are confined to the reported cursor union / bar rects.
        for (int y = 0; y < UI::ScreenH; ++y)
            for (int x = 0; x < UI::ScreenW; ++x)
            {
                bool dirty = false;
                for (const auto &r : damage)
                    dirty = dirty || (x >= r.x && x < r.Right() && y >= r.y && y < r.Bottom());
                if (dirty) continue;
                const size_t at = (y * UI::ScreenW + x) * 4;
                ok = ok && std::equal(pixels.begin() + at, pixels.begin() + at + 4, before.begin() + at);
            }
        // Same-state full reference checks every frame, including the final
        // change from travelling to settled highlight drawing order.
        auto reference = std::vector<UI::u8>(pixels.size(), 0);
        UI::Surface ref = surface; ref.origin = reference.data();
        UI::Canvas full(ref); full.FillRect(area, UI::Rgb(0, 0, 0)); draw(full, true);
        ok = ok && pixels == reference;
        M::End();
    }
    ok = ok && partial && pixels == expected;
    M::Begin(screen); ok = ok && !M::Active(screen); M::End();
    // Hi-res callbacks must use the same backend policy as the production
    // callbacks: snap once, then no renderer calls or dirty publication.
    const auto backend = UI::Layer::s_hiRes;
    UI::Layer::s_hiRes = UI::HiResBackend{HiResScreenSmoke::Ready, HiResScreenSmoke::Setup,
                                        HiResScreenSmoke::Present, HiResScreenSmoke::Hide};
    UI::Layer hi;
    ok = hi.SetupHiRes(surface, area, 0, UI::MenuSlot, pixels.data(), pixels.size()) && ok;
    ok = ok && !hi.CanAnimate();
    M::Begin(screen, true, hi.CanAnimate());
    M::Render(screen, hi, true, [&](UI::Canvas &c) { draw(c, false); }); M::End();
    M::Begin(screen, false, hi.CanAnimate());
    M::Render(screen, hi, true, [&](UI::Canvas &c) { draw(c, true); }); M::End();
    const auto snapped = HiResScreenSmoke::staging;
    M::Begin(screen, false, hi.CanAnimate());
    ok = ok && !M::Active(screen);
    M::Render(screen, hi, false, [&](UI::Canvas &) { ok = false; }); M::End();
    ok = ok && snapped == HiResScreenSmoke::staging;
    // A fresh full target draw must be byte-identical to the snapped target.
    UI::Canvas hiCanvas = hi.Begin(); draw(hiCanvas, true);
    ok = ok && snapped == HiResScreenSmoke::staging;
    hi.Hide(); UI::Layer::s_hiRes = backend;
    SetSettings(saved);
    M::Begin(screen, true); // restore the motion-off preview context
    return ok;
}
