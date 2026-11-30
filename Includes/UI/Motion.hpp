#pragma once

#include "UI/Layer.hpp"

namespace OneScreen { namespace UI { namespace Motion {
    constexpr unsigned CursorFrames = 8;
    constexpr unsigned GaugeFrames = 24;

    // Integer quadratic ease-out, including exact endpoints. No clock or allocation.
    int Ease(int from, int to, unsigned frame, unsigned frames);

    enum class Screen { XMenu, Party, Bag };
    // OSD thread only. Begin once per visible top-screen callback; End after
    // drawing. Standalone renderers (including battle callers) stay instantaneous.
    void Begin(Screen screen, bool reset = false, bool animate = true);
    void End(bool drawn = true);
    void Reset(Screen screen);
    bool Active(Screen screen);
    Rect Cursor(Screen screen, const Rect &target, int identity = 0);
    // Actual painted cursor footprint (including antialiasing), in screen pixels.
    void CursorBounds(Screen screen, const Rect &bounds);
    int Gauge(Screen screen, unsigned slot, int hp, int maxHp, unsigned identity, const Rect &bounds = Rect{});
    Rect Damage(Screen screen, unsigned region); // cursor, then six separate bars
    Rect RedrawDamage(Screen screen, unsigned region); // bounded painted regions, including hollow Party frames
    bool FullRedraw(Screen screen); // live motion setting/backend transition
    void FullBegin(Screen screen);
    void FullEnd(Screen screen);

    // Real view changes draw once in full. Animation-only callbacks reconstruct
    // background/content/overlay inside bounded sub-surfaces, without new buffers.
    template<class Draw>
    void Render(Screen screen, Layer &layer, bool changed, Draw draw)
    {
        if (changed || FullRedraw(screen))
        {
            FullBegin(screen);
            Canvas canvas = layer.Begin();
            draw(canvas);
            FullEnd(screen);
        }
        else if (layer.CanAnimate())
            for (unsigned i = 0; i < 22; ++i)
            {
                const Rect r = RedrawDamage(screen, i);
                if (r.Empty()) continue;
                Canvas canvas = layer.Begin(r);
                draw(canvas);
            }
    }
} } }
