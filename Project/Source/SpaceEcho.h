#pragma once
// The echo of Sonify's Space Lifter 4 with the parts it is built from, copied
// from SonifySpace.h. Only the two longest times are shorter, to save memory.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
namespace SonifySpace
{
    constexpr float pi = 3.14159265358979f;
    constexpr float twoPi = 6.28318530717959f;

    inline float clampf (float x, float lo, float hi) noexcept   { return std::min (hi, std::max (lo, x)); }

    /** tanh, near enough for saturation: odd, unity slope at 0, flat past +-3. */
    inline float softClip (float x) noexcept
    {
        x = clampf (x, -3.0f, 3.0f);
        const auto x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    /** Saturation by drive (small signals pass at unity; the more drive, the sooner it bends). */
    inline float saturate (float x, float drive) noexcept    { return softClip (x * drive) / drive; }

    /** A sine from a phase 0..1 (a refined parabola, within 0.1%): for LFOs. */
    inline float lfoSine (float phase) noexcept
    {
        const auto t = 2.0f * phase - 1.0f;
        const auto y = -4.0f * t * (1.0f - std::abs (t));
        return 0.225f * (y * std::abs (y) - y) + y;
    }

    inline float wrap01 (float phase) noexcept   { return phase - std::floor (phase); }

    /** The one-pole coefficient that settles in about ms milliseconds. */
    inline float settle (float ms, float rate) noexcept
    {
        return 1.0f - std::exp (-1.0f / std::max (1.0f, ms * 0.001f * rate));
    }

    inline float dbToGain (float db) noexcept   { return std::pow (10.0f, db / 20.0f); }

    //==============================================================================
    struct Lfo
    {
        float phase = 0.0f, step = 0.0f;

        void setRate (float hz, float rate) noexcept   { step = hz / rate; }
        float next() noexcept
        {
            phase += step;
            phase -= std::floor (phase);
            return lfoSine (phase);
        }
    };

    struct Random
    {
        uint32_t state = 0x9E3779B9u;

        explicit Random (uint32_t seed = 0x9E3779B9u) : state (seed != 0 ? seed : 1u) {}

        /** -1..1 */
        float next() noexcept
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return static_cast<float> (static_cast<int32_t> (state)) * (1.0f / 2147483648.0f);
        }
    };

    struct Smooth
    {
        float value = 0.0f, target = 0.0f, coefficient = 1.0f;

        void setTime (float ms, float rate) noexcept   { coefficient = settle (ms, rate); }
        void jump (float v) noexcept                   { value = target = v; }
        float next() noexcept                          { value += coefficient * (target - value); return value; }
    };

    //==============================================================================
    /** A delay line, read before each write: at(1) is the last sample written. */
    class DelayLine
    {
    public:
        void allocate (int maxDelaySamples)
        {
            int size = 8;

            while (size < maxDelaySamples + 8)
                size <<= 1;

            buffer.assign (static_cast<size_t> (size), 0.0f);
            mask = size - 1;
            pos = 0;
        }

        void clear() noexcept                   { std::fill (buffer.begin(), buffer.end(), 0.0f); }
        float longest() const noexcept          { return static_cast<float> (mask - 4); }

        void write (float x) noexcept
        {
            buffer[static_cast<size_t> (pos)] = x;
            pos = (pos + 1) & mask;
        }

        float at (int delay) const noexcept     { return buffer[static_cast<size_t> ((pos - delay) & mask)]; }

        float readLinear (float delay) const noexcept
        {
            delay = clampf (delay, 1.0f, longest());
            const auto i = static_cast<int> (delay);
            const auto f = delay - static_cast<float> (i);
            const auto a = at (i);
            return a + f * (at (i + 1) - a);
        }

        /** Hermite: for modulated reads (no dulling, no zipper). */
        float readCubic (float delay) const noexcept
        {
            delay = clampf (delay, 2.0f, longest());
            const auto i = static_cast<int> (delay);
            const auto f = delay - static_cast<float> (i);
            const auto p0 = at (i - 1), p1 = at (i), p2 = at (i + 1), p3 = at (i + 2);
            const auto c1 = 0.5f * (p2 - p0);
            const auto c2 = p0 - 2.5f * p1 + 2.0f * p2 - 0.5f * p3;
            const auto c3 = 0.5f * (p3 - p0) + 1.5f * (p1 - p2);
            return ((c3 * f + c2) * f + c1) * f + p1;
        }

    private:
        std::vector<float> buffer = std::vector<float> (8, 0.0f);
        int mask = 7, pos = 0;
    };

    /** A Schroeder allpass around its own line (kept public: a plate's taps read inside it). */
    struct Allpass
    {
        DelayLine line;

        float process (float x, float delay, float g) noexcept
        {
            const auto delayed = line.readLinear (delay);
            const auto w = x + g * delayed;
            line.write (w);
            return delayed - g * w;
        }

        float processCubic (float x, float delay, float g) noexcept
        {
            const auto delayed = line.readCubic (delay);
            const auto w = x + g * delayed;
            line.write (w);
            return delayed - g * w;
        }
    };

    struct OnePole
    {
        float a = 1.0f, z = 0.0f;

        void setCutoff (float hz, float rate) noexcept   { a = 1.0f - std::exp (-twoPi * clampf (hz, 1.0f, 0.49f * rate) / rate); }
        float lowpass (float x) noexcept                 { z += a * (x - z); return z; }
        float highpass (float x) noexcept                { return x - lowpass (x); }
        void reset() noexcept                            { z = 0.0f; }
    };

    /** RBJ low- and high-pass (transposed direct form II). */
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f, z1 = 0.0f, z2 = 0.0f;

        void lowpass (float hz, float q, float rate) noexcept    { design (hz, q, rate, true); }
        void highpass (float hz, float q, float rate) noexcept   { design (hz, q, rate, false); }

        void design (float hz, float q, float rate, bool low) noexcept
        {
            const auto w = twoPi * clampf (hz, 10.0f, 0.45f * rate) / rate;
            const auto cs = std::cos (w);
            const auto alpha = std::sin (w) / (2.0f * q);
            const auto a0 = 1.0f + alpha;

            if (low)
            {
                b1 = (1.0f - cs) / a0;
                b0 = b2 = 0.5f * b1;
            }
            else
            {
                b1 = -(1.0f + cs) / a0;
                b0 = b2 = -0.5f * b1;
            }

            a1 = -2.0f * cs / a0;
            a2 = (1.0f - alpha) / a0;
        }

        void pass() noexcept   { b0 = 1.0f; b1 = b2 = a1 = a2 = 0.0f; }

        float process (float x) noexcept
        {
            const auto y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }

        void reset() noexcept   { z1 = z2 = 0.0f; }
    };

    /** Darker or brighter around 1 kHz: -1 is 6 dB down above and up below, +1 the other way. */
    struct Tilt
    {
        OnePole split;
        float low = 1.0f, high = 1.0f;

        void set (float colour, float rate) noexcept
        {
            split.setCutoff (1000.0f, rate);
            high = dbToGain (6.0f * colour);
            low = 1.0f / high;
        }

        float process (float x) noexcept
        {
            const auto lo = split.lowpass (x);
            return low * lo + high * (x - lo);
        }
    };

    /** An early digital box's converters: band-limited, held at a lower rate, 12 bits. The bits
        are companded (the quiet quantised finer, as a floating-point or mu-law converter does):
        a tail fades into grit instead of stopping dead the moment it falls under the last bit. */
    struct Degrade
    {
        Biquad before, after;
        int hold = 1, count = 0;
        float held = 0.0f, steps = 2048.0f;

        void prepare (float rate, float targetRate, float bandwidthHz, int bits) noexcept
        {
            hold = std::max (1, static_cast<int> (std::lround (rate / targetRate)));
            before.lowpass (std::min (bandwidthHz, 0.45f * rate / static_cast<float> (hold)), 0.707f, rate);
            after.lowpass (std::min (bandwidthHz * 1.3f, 0.45f * rate), 0.707f, rate);
            steps = static_cast<float> (1 << (bits - 1));
        }

        float process (float x) noexcept
        {
            x = before.process (x);

            if (++count >= hold)
            {
                count = 0;
                const auto v = clampf (x, -1.5f, 1.5f);
                const auto q = std::round (std::sqrt (std::abs (v)) * steps) / steps;   // its square root, in the bits
                held = v < 0.0f ? -q * q : q * q;
            }

            return after.process (held);
        }

        void reset() noexcept   { before.reset(); after.reset(); held = 0.0f; count = 0; }
    };

    //==============================================================================
    // THE ECHO
    //==============================================================================
    enum class EchoMode : int { single, dual, pingPong, rhythm };
    enum class EchoStyle : int { tape, bbd, oilCan, clean, vintage };

    struct EchoSettings
    {
        EchoMode mode = EchoMode::single;
        EchoStyle style = EchoStyle::tape;
        float timeMs = 375.0f;              // an echo (Rhythm: a step)
        float time2 = 0.75f;                // Dual: the second echo's time against the first
        float feedback = 0.35f;             // 0..1
        float groove = 0.0f;                // -0.5..0.5: every second echo late (+) or early (-)
        float feelMs = 0.0f;                // every echo late (+) or early (-)
        float accent = 0.0f;                // -1..1: the first (+) or second (-) of each pair louder
        float drive = 0.3f;                 // 0..1
        float mod = 0.25f;                  // 0..1
        bool freeze = false;
        std::array<float, 16> taps {};      // Rhythm: each step's level, 0..1
    };

    /** Two lines (A and B) that make every mode: Single and Ping-Pong pass the sound from one to
        the other (each its own time: groove), Dual keeps each to itself, Rhythm reads sixteen
        steps off A. Whatever goes in is coloured by the style, every pass. */
    class Echo
    {
    public:
        static constexpr float longestSeconds = 5.0f;         // an echo's time, at most (B's line). 10.5 in Sonify
        static constexpr float longestRhythmSeconds = 5.0f;   // A's line. 21.25 in Sonify, for Rhythm, which Strum Live does not use

        void prepare (double sampleRate)
        {
            rate = static_cast<float> (sampleRate > 0.0 ? sampleRate : 48000.0);

            lines[0].allocate (static_cast<int> (longestRhythmSeconds * rate));
            lines[1].allocate (static_cast<int> (longestSeconds * rate));

            for (auto& c : colour)
            {
                c.smear1.line.allocate (static_cast<int> (0.02f * rate));
                c.smear2.line.allocate (static_cast<int> (0.02f * rate));
            }

            timeA.setTime (90.0f, rate);
            timeB.setTime (90.0f, rate);
            feel.setTime (90.0f, rate);
            feedback.setTime (30.0f, rate);
            inputGain.setTime (30.0f, rate);
            fade.setTime (6.0f, rate);
            fade.jump (1.0f);
            inputGain.jump (1.0f);

            prepared = true;
            applied = false;
            set (settings);
            reset();
        }

        void reset() noexcept
        {
            for (auto& line : lines)
                line.clear();

            for (auto& c : colour)
            {
                c.high.reset();
                c.low1.reset();
                c.low2.reset();
                c.smear1.line.clear();
                c.smear2.line.clear();
                c.degrade.reset();
            }

            backA = backB = 0.0f;
        }

        /** jump: at once, no glides or fades (its first settings, before it plays). */
        void set (const EchoSettings& s, bool jump = false) noexcept
        {
            if (jump && prepared)
            {
                if (s.mode != settings.mode)
                    reset();

                applied = false;
                pending = false;
                fade.jump (1.0f);
                inputGain.jump (s.freeze ? 0.0f : 1.0f);
            }

            const auto changed = applied && (s.mode != settings.mode || s.style != settings.style);
            settings = s;

            if (! prepared)
                return;

            if (changed)
            {
                pending = true;
                fade.target = 0.0f;
            }

            applyTimes (! applied);
            feedback.target = s.freeze ? 1.0f : clampf (s.feedback, 0.0f, 1.0f);
            inputGain.target = s.freeze ? 0.0f : 1.0f;

            if (! pending)
                applyStyle();

            if (! applied)
                feedback.jump (feedback.target);

            applied = true;
        }

        /** The time only (the song's tempo moves it every block). */
        void setTime (float ms) noexcept
        {
            if (std::abs (ms - settings.timeMs) > 1.0e-3f)
            {
                settings.timeMs = ms;
                applyTimes (false);

                if (settings.style == EchoStyle::bbd && ! pending)
                    applyStyle();
            }
        }

        /** The echoes now (before what comes in is written). */
        void read (float& outL, float& outR) noexcept
        {
            const auto tA = timeA.next(), tB = timeB.next(), dt = feel.next();
            const auto mA = modulation (0), mB = modulation (1);
            const auto f = fade.next();
            const auto& s = settings;

            if (s.mode == EchoMode::rhythm)
            {
                const auto step = tA;
                const auto groove = clampf (s.groove, -0.5f, 0.5f);
                float l = 0.0f, r = 0.0f;

                for (int k = 1; k <= 16; ++k)
                {
                    const auto level = s.taps[static_cast<size_t> (k - 1)];

                    if (level < 1.0e-4f)
                        continue;

                    const auto at = (static_cast<float> (k) + ((k & 1) != 0 ? groove : 0.0f)) * step + dt + mA;
                    const auto onBeat = (k % 4) == 0;
                    const auto accent = onBeat ? std::min (1.0f, 1.0f + s.accent) : std::min (1.0f, 1.0f - s.accent);
                    const auto v = level * accent * lines[0].readCubic (std::max (2.0f, at));
                    const auto pan = (k & 1) != 0 ? -0.35f : 0.35f;
                    l += v * (1.0f - pan);
                    r += v * (1.0f + pan);
                }

                backA = lines[0].readCubic (16.0f * step + mA);
                backB = 0.0f;
                outL = 0.6f * f * l;
                outR = 0.6f * f * r;
                return;
            }

            backA = lines[0].readCubic (tA + mA);
            backB = lines[1].readCubic (tB + mB);

            const auto outA = lines[0].readCubic (std::max (2.0f, tA + dt + mA));
            const auto outB = lines[1].readCubic (std::max (2.0f, tB + dt + mB));
            const auto gA = std::min (1.0f, 1.0f + s.accent), gB = std::min (1.0f, 1.0f - s.accent);

            switch (s.mode)
            {
                case EchoMode::single:
                    outL = outR = f * (gA * outA + gB * outB);
                    break;

                case EchoMode::dual:
                case EchoMode::pingPong:
                    outL = f * gA * outA;
                    outR = f * gB * outB;
                    break;

                case EchoMode::rhythm:
                    break;
            }
        }

        /** What comes in (mono), written after read(). returnL/R and diffuse: what goes back
            round the loop in place of the echoes (a reverb in the loop), and how much of it. */
        void write (float in, float returnL = 0.0f, float returnR = 0.0f, float diffuse = 0.0f) noexcept
        {
            const auto x = in * inputGain.next();
            const auto fb = feedback.next();
            const auto loopA = backA + diffuse * (returnL - backA);
            const auto loopB = backB + diffuse * (returnR - backB);

            switch (settings.mode)
            {
                case EchoMode::single:
                case EchoMode::pingPong:
                    lines[0].write (colourOf (0, x + fb * loopB));
                    lines[1].write (colourOf (1, fb * loopA));
                    break;

                case EchoMode::dual:
                    lines[0].write (colourOf (0, x + fb * loopA));
                    lines[1].write (colourOf (1, x + fb * loopB));
                    break;

                case EchoMode::rhythm:
                    lines[0].write (colourOf (0, x + fb * (backA + diffuse * (0.5f * (returnL + returnR) - backA))));
                    lines[1].write (0.0f);
                    break;
            }

            if (pending && fade.value < 0.001f)
            {
                pending = false;
                reset();
                applyStyle();
                fade.target = 1.0f;
            }
        }

        const EchoSettings& getSettings() const noexcept   { return settings; }

    private:
        struct Colour
        {
            OnePole high;
            Biquad low1, low2;
            Allpass smear1, smear2;
            Degrade degrade;
            Lfo wow, flutter;
            Random random;
            float drift = 0.0f;
        };

        void applyTimes (bool jump) noexcept
        {
            const auto& s = settings;
            const auto t = clampf (s.timeMs, 1.0f, 4000.0f) * 0.001f * rate;
            const auto groove = clampf (s.groove, -0.5f, 0.5f);
            const auto most = longestSeconds * rate - 0.2f * rate;
            float a = t, b = t;

            switch (s.mode)
            {
                case EchoMode::single:
                case EchoMode::pingPong:
                    a = t * (1.0f + groove);
                    b = t * (1.0f - groove);
                    break;

                case EchoMode::dual:
                    a = t;
                    b = t * clampf (s.time2, 0.1f, 2.0f) + groove * t;
                    break;

                case EchoMode::rhythm:
                    a = b = std::min (t, (longestRhythmSeconds * rate - 0.2f * rate) / 17.0f);   // the 16th step and its tap fit A's line
                    break;
            }

            timeA.target = clampf (a, 4.0f, most);
            timeB.target = clampf (b, 4.0f, most);

            const auto shortest = std::min (timeA.target, timeB.target);
            feel.target = clampf (s.feelMs * 0.001f * rate, -0.5f * shortest, 0.25f * rate);

            if (jump)
            {
                timeA.jump (timeA.target);
                timeB.jump (timeB.target);
                feel.jump (feel.target);
            }
        }

        void applyStyle() noexcept
        {
            const auto& s = settings;
            const auto drive = clampf (s.drive, 0.0f, 1.0f);
            const auto seconds = timeA.target / rate;

            for (size_t i = 0; i < colour.size(); ++i)
            {
                auto& c = colour[i];
                const auto side = i == 0 ? 1.0f : 1.13f;

                switch (s.style)
                {
                    case EchoStyle::tape:
                        c.high.setCutoff (45.0f, rate);
                        c.low1.lowpass (7200.0f - 2000.0f * drive, 0.6f, rate);
                        c.low2.pass();
                        c.wow.setRate (0.62f * side, rate);
                        c.flutter.setRate (6.3f * side, rate);
                        wowMs = 1.0f;
                        flutterMs = 0.07f;
                        driftMs = 0.35f;
                        driveAmount = 1.0f + 3.5f * drive;
                        break;

                    case EchoStyle::bbd:
                    {
                        // A bucket brigade loses its top the longer it holds the sound.
                        const auto cut = clampf (4500.0f * std::sqrt (0.25f / std::max (0.02f, seconds)), 1800.0f, 7500.0f);
                        c.high.setCutoff (80.0f, rate);
                        c.low1.lowpass (cut, 0.7f, rate);
                        c.low2.lowpass (cut * 1.15f, 0.55f, rate);
                        c.wow.setRate (0.38f * side, rate);
                        c.flutter.setRate (0.0f, rate);
                        wowMs = 0.55f;
                        flutterMs = 0.0f;
                        driftMs = 0.0f;
                        driveAmount = 1.0f + 2.0f * drive;
                        break;
                    }

                    case EchoStyle::oilCan:
                        c.high.setCutoff (120.0f, rate);
                        c.low1.lowpass (3300.0f, 0.65f, rate);
                        c.low2.pass();
                        c.wow.setRate (4.6f * side, rate);
                        c.flutter.setRate (0.31f * side, rate);
                        wowMs = 1.5f;
                        flutterMs = 0.6f;
                        driftMs = 0.1f;
                        driveAmount = 1.0f + 2.5f * drive;
                        break;

                    case EchoStyle::clean:
                        c.high.setCutoff (10.0f, rate);
                        c.low1.lowpass (0.45f * rate, 0.707f, rate);
                        c.low2.pass();
                        c.wow.setRate (0.25f * side, rate);
                        c.flutter.setRate (0.0f, rate);
                        wowMs = 0.0f;
                        flutterMs = 0.0f;
                        driftMs = 0.0f;
                        driveAmount = 0.3f + 1.2f * drive;
                        break;

                    case EchoStyle::vintage:
                        c.high.setCutoff (50.0f, rate);
                        c.low1.pass();
                        c.low2.pass();
                        c.degrade.prepare (rate, 22050.0f, 7000.0f, 12);
                        c.wow.setRate (0.21f * side, rate);
                        c.flutter.setRate (0.0f, rate);
                        wowMs = 0.15f;
                        flutterMs = 0.0f;
                        driftMs = 0.0f;
                        driveAmount = 0.6f + 2.0f * drive;
                        break;
                }
            }

            depthScale = clampf (s.mod, 0.0f, 1.0f) * 4.0f;
        }

        float modulation (size_t line) noexcept
        {
            auto& c = colour[line];
            const auto w = c.wow.next(), fl = c.flutter.next();

            if (driftMs > 0.0f)
                c.drift += 0.0005f * (c.random.next() - c.drift);

            const auto ms = depthScale * (wowMs * w + flutterMs * fl + driftMs * 8.0f * c.drift);
            return ms * 0.001f * rate;
        }

        float colourOf (size_t line, float x) noexcept
        {
            auto& c = colour[line];

            if (settings.freeze)
                return saturate (x, 0.3f);

            x = c.high.highpass (x);
            x = c.low2.process (c.low1.process (x));

            switch (settings.style)
            {
                case EchoStyle::oilCan:
                    x = c.smear1.process (x, 0.0037f * rate, 0.6f);
                    x = c.smear2.process (x, 0.0091f * rate, 0.5f);
                    break;

                case EchoStyle::vintage:
                    x = c.degrade.process (x);
                    break;

                case EchoStyle::tape:
                case EchoStyle::bbd:
                case EchoStyle::clean:
                    break;
            }

            return saturate (x, driveAmount);
        }

        EchoSettings settings;
        float rate = 48000.0f;
        bool prepared = false, applied = false, pending = false;

        std::array<DelayLine, 2> lines;
        std::array<Colour, 2> colour { Colour { {}, {}, {}, {}, {}, {}, {}, {}, Random (0x1234567u) },
                                       Colour { {}, {}, {}, {}, {}, {}, {}, {}, Random (0x7654321u) } };
        Smooth timeA, timeB, feel, feedback, inputGain, fade;
        float backA = 0.0f, backB = 0.0f;
        float wowMs = 1.0f, flutterMs = 0.07f, driftMs = 0.35f, depthScale = 1.0f, driveAmount = 2.0f;
    };
}
