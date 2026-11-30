#include "UI/Motion.hpp"

#include <algorithm>

namespace OneScreen { namespace UI { namespace Motion {
    int Ease(int from, int to, unsigned frame, unsigned frames)
    {
        if (frames == 0 || frame >= frames)
            return to;
        const std::int64_t n = frames, left = frames - frame;
        return from + static_cast<int>((static_cast<std::int64_t>(to) - from)
                                      * (n * n - left * left) / (n * n));
    }

    struct Value
    {
        int from = 0, target = 0, current = 0;
        unsigned frame = 0, duration = 0;
        bool Moving() const { return frame < duration; }
        void Snap(int n) { from = target = current = n; frame = duration = 0; }
        void Target(int n, unsigned frames)
        {
            if (n == target) return;
            from = current; target = n; frame = 0; duration = frames;
        }
        void Step()
        {
            if (Moving()) current = Ease(from, target, ++frame, duration);
        }
    };
    struct GaugeState
    {
        Value value;
        unsigned identity = 0;
        int maximum = 0;
        bool valid = false;
        Rect bounds{};
    };
    struct State
    {
        Value x, y;
        Rect cursor{};
        int identity = 0;
        bool valid = false, dirty = false, enabled = true;
        bool full = false;
        Rect bounds{}, damage[7]{};
        GaugeState gauges[6];
    };
    static State states[3];
    static int context = -1;
    static State &Get(Screen screen) { return states[static_cast<unsigned>(screen)]; }

    void Reset(Screen screen) { Get(screen) = State{}; }
    static Rect Union(const Rect &a, const Rect &b)
    {
        if (a.Empty()) return b;
        if (b.Empty()) return a;
        const int x = std::min(a.x, b.x), y = std::min(a.y, b.y);
        return Rect{ x, y, std::max(a.Right(), b.Right()) - x, std::max(a.Bottom(), b.Bottom()) - y };
    }
    void Begin(Screen screen, bool reset, bool animate)
    {
        if (reset) Reset(screen);
        context = static_cast<int>(screen);
        State &s = Get(screen);
        const bool enabled = GetSettings().uiMotion && animate;
        s.full = s.full || s.enabled != enabled;
        s.dirty = s.dirty || s.enabled != enabled;
        s.enabled = enabled;
        const auto step = [&](Value &v)
        {
            s.dirty = s.dirty || v.Moving();
            if (enabled) v.Step(); else v.Snap(v.target);
        };
        const int oldX = s.x.current, oldY = s.y.current;
        const bool cursorMoving = s.x.Moving() || s.y.Moving();
        step(s.x); step(s.y);
        if (cursorMoving)
        {
            const Rect old = s.bounds;
            s.bounds.x += s.x.current - oldX;
            s.bounds.y += s.y.current - oldY;
            s.damage[0] = Union(s.damage[0], Union(old, s.bounds));
        }
        for (unsigned i = 0; i < 6; ++i)
        {
            auto &g = s.gauges[i];
            if (g.value.Moving()) s.damage[i + 1] = Union(s.damage[i + 1], g.bounds);
            step(g.value);
        }
    }
    void End(bool drawn)
    {
        if (drawn && context >= 0)
        {
            State &s = states[context];
            s.dirty = s.full = false;
            for (auto &r : s.damage) r = Rect{};
        }
        context = -1;
    }
    bool Active(Screen screen)
    {
        const State &s = Get(screen);
        if (s.dirty || s.x.Moving() || s.y.Moving()) return true;
        for (const auto &g : s.gauges) if (g.value.Moving()) return true;
        return false;
    }
    Rect Cursor(Screen screen, const Rect &target, int identity)
    {
        if (context != static_cast<int>(screen)) return target;
        State &s = Get(screen);
        if (!s.enabled || !s.valid || s.identity != identity)
        {
            s.x.Snap(target.x); s.y.Snap(target.y);
        }
        else
        {
            s.x.Target(target.x, CursorFrames); s.y.Target(target.y, CursorFrames);
        }
        s.valid = true; s.identity = identity; s.cursor = target;
        return Rect{ s.x.current, s.y.current, target.w, target.h };
    }
    void CursorBounds(Screen screen, const Rect &bounds)
    {
        if (context == static_cast<int>(screen)) Get(screen).bounds = bounds;
    }
    Rect Damage(Screen screen, unsigned region)
    {
        return region < 7 ? Get(screen).damage[region] : Rect{};
    }
    bool FullRedraw(Screen screen) { return Get(screen).full; }
    void FullBegin(Screen screen)
    {
        State &s = Get(screen);
        s.bounds = Rect{};
        for (auto &g : s.gauges) g.bounds = Rect{};
    }
    void FullEnd(Screen screen)
    {
        State &s = Get(screen);
        // A mode change may stop drawing a cursor/bar (summary, empty party,
        // eggs, Bag popup). Hidden values must not schedule animation redraws.
        if (s.bounds.Empty())
        {
            s.x.Snap(s.x.target); s.y.Snap(s.y.target); s.valid = false;
        }
        for (auto &g : s.gauges)
            if (g.bounds.Empty()) { g.value.Snap(g.value.target); g.valid = false; }
    }
    int Gauge(Screen screen, unsigned slot, int hp, int maxHp, unsigned identity, const Rect &bounds)
    {
        if (context != static_cast<int>(screen) || slot >= 6) return hp;
        State &s = Get(screen);
        GaugeState &g = s.gauges[slot];
        g.bounds = bounds;
        if (!s.enabled || !g.valid || g.identity != identity || g.maximum != maxHp)
            g.value.Snap(hp);
        else
            g.value.Target(hp, GaugeFrames);
        g.valid = true; g.identity = identity; g.maximum = maxHp;
        return g.value.current;
    }
} } }
