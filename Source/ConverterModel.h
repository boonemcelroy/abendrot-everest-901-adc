// Fuji: model of a stereo multi-bit analogue-to-digital converter.
// Pure C++17, no JUCE, so the same code runs in the plugin and in the test bench.
//
// Signal path (per channel):
//   host audio -> volts -> receiver stage -> input coupling -> sensitivity switch
//   -> crosstalk + noise -> converter driver -> clock jitter -> anti-alias filter,
//   sampled at the converter rate -> multi-bit conversion -> 24-bit word -> host rate
//
// Every number in Calibration is an ESTIMATE. The manufacturer publishes the switch
// positions, sample rates and word length, but no distortion, noise, filter or
// jitter figures. Replace these with bench measurements to match a real unit.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <numeric>
#include <vector>

namespace fuji
{
constexpr double kPi = 3.14159265358979323846;

// Published: six positions, 24-bit words, three sensitivities.
constexpr std::array<int, 6> kRates { 44100, 48000, 88200, 96000, 176400, 192000 };
constexpr std::array<double, 3> kSensitivityDbu { 16.0, 18.0, 20.0 };

inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }

struct Calibration
{
    // Receiver stage. 1.0 = peak of a +20 dBu sine.
    double receiverH2 = 2.5e-6;       // x^2 coefficient: H2 near -118 dB at +20 dBu
    double receiverH3 = 3.0e-6;       // x^3 coefficient: H3 near -122 dB at +20 dBu
    double receiverSlew = 2.0e-6;     // x^2 dx/dt: distortion that rises with frequency
    double receiverKnee = 1.50;       // start of rail compression (about +23.5 dBu)
    double receiverRail = 1.80;       // supply limit (about +25 dBu)
    double couplingHz = 0.7;          // input coupling corner
    double bandwidthHz = 140000.0;    // analogue bandwidth

    // Converter driver. 1.0 = 0 dBFS.
    double driverH2 = 3.0e-6;         // H2 near -116 dB at 0 dBFS
    double driverH3 = 5.0e-6;         // H3 near -118 dB at 0 dBFS
    double driverSlew = 1.5e-6;

    double noiseDbfs = -120.0;        // RMS in 20 Hz to 20 kHz, relative to 0 dBFS sine RMS
    double flickerHz = 30.0;          // noise rises below this
    double crosstalkDb = -122.0;      // at 1 kHz, rising 6 dB per octave
    double channelGainErrorDb = 0.006;// left +, right -

    // Clock, RMS seconds.
    double jitterInternal = 1.6e-12;
    double wanderInternal = 12.0e-12;
    double jitterExternal = 1.2e-12;
    double wanderExternal = 5.0e-12;
    double wanderHz = 12.0;

    // Multi-bit level mismatch left over after element rotation.
    double levelErrorAmount = 2.5e-7;
    double levelErrorCycles = 15.5;

    // Anti-alias filter, as fractions of the converter sample rate.
    double passEdge = 0.4535;
    double stopEdge = 0.5465;
    double stopDb = 118.0;
};

//==============================================================================
struct Noise
{
    explicit Noise (std::uint64_t seed = 1) : state (seed * 0x9E3779B97F4A7C15ull | 1ull) {}

    double uniform() // -0.5 to 0.5
    {
        state ^= state << 13; state ^= state >> 7; state ^= state << 17;
        return (double) (state >> 11) * (1.0 / 9007199254740992.0) - 0.5;
    }

    double gaussian() // unit variance, sum of uniforms
    {
        return (uniform() + uniform() + uniform() + uniform()) * 1.7320508075688772;
    }

    std::uint64_t state;
};

//==============================================================================
// Kaiser-windowed linear-phase low-pass, arranged as L polyphase branches.
struct FilterTable
{
    int up = 1, down = 1, taps = 1;
    int delayVirtual = 0;                 // group delay at inputRate * up
    std::vector<double> coeffs;           // [phase * taps + tap]

    static double bessel0 (double x)
    {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 200; ++k)
        {
            term *= (x * 0.5 / k) * (x * 0.5 / k);
            sum += term;
            if (term < sum * 1.0e-18) break;
        }
        return sum;
    }

    // The group delay plus delayOffset is rounded up to a multiple of delayMultiple
    // virtual samples, so that total plugin latency is a whole number of samples.
    void design (int inRate, int outRate, double passHz, double stopHz, double stopDb,
                 int delayMultiple, int delayOffset = 0)
    {
        const int g = std::gcd (inRate, outRate);
        up = outRate / g;
        down = inRate / g;

        const double virtualRate = (double) inRate * up;
        const double order = (stopDb - 7.95) / (2.285 * 2.0 * kPi * (stopHz - passHz) / virtualRate);
        const int half = (int) std::ceil (order * 0.5);
        delayVirtual = ((half + delayOffset + delayMultiple - 1) / delayMultiple) * delayMultiple - delayOffset;

        const int length = 2 * delayVirtual + 1;
        taps = (length + up - 1) / up;
        coeffs.assign ((size_t) up * (size_t) taps, 0.0);

        const double beta = 0.1102 * (stopDb - 8.7);
        const double norm = 1.0 / bessel0 (beta);
        const double fc = 0.5 * (passHz + stopHz) / virtualRate;

        for (int n = 0; n < length; ++n)
        {
            const int m = n - delayVirtual;
            if (std::abs (m) > half) continue;
            const double r = (double) m / (double) (half + 1);
            const double w = bessel0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) * norm;
            const double s = m == 0 ? 2.0 * fc : std::sin (2.0 * kPi * fc * m) / (kPi * m);
            coeffs[(size_t) (n % up) * (size_t) taps + (size_t) (n / up)] = s * w;
        }

        // Unity DC gain on every branch removes phase-dependent gain ripple.
        for (int p = 0; p < up; ++p)
        {
            double sum = 0.0;
            double* c = coeffs.data() + (size_t) p * (size_t) taps;
            for (int t = 0; t < taps; ++t) sum += c[t];
            for (int t = 0; t < taps; ++t) c[t] /= sum;
        }
    }
};

//==============================================================================
// Exact rational-ratio resampler. Push one input, then pull while ready() is true.
class Resampler
{
public:
    // Reserve once for the longest table, so that setTable never allocates.
    void reserve (int maxTaps) { history.assign ((size_t) maxTaps * 2, 0.0); }

    void setTable (const FilterTable* t)
    {
        table = t;
        reset();
    }

    void reset()
    {
        std::fill (history.begin(), history.end(), 0.0);
        write = 0;
        phase = 0;
        pending = 0;
        primed = false;
    }

    void push (double x)
    {
        const int n = table->taps;
        write = write == 0 ? n - 1 : write - 1;
        history[(size_t) write] = history[(size_t) (write + n)] = x;

        if (primed) --pending;
        else        primed = true;       // output 0 belongs to input 0
    }

    // pending = inputs still needed before the next output instant.
    bool ready() const { return primed && pending <= 0; }

    double pull()
    {
        const int n = table->taps;
        const double* h = table->coeffs.data() + (size_t) phase * (size_t) n;
        const double* x = history.data() + write;
        double a = 0.0, b = 0.0, c = 0.0, d = 0.0;
        int i = 0;
        for (; i + 4 <= n; i += 4)
        {
            a += h[i] * x[i];         b += h[i + 1] * x[i + 1];
            c += h[i + 2] * x[i + 2]; d += h[i + 3] * x[i + 3];
        }
        for (; i < n; ++i) a += h[i] * x[i];

        phase += table->down;
        pending += phase / table->up;
        phase %= table->up;
        return a + b + c + d;
    }

private:
    const FilterTable* table = nullptr;
    std::vector<double> history;
    int write = 0, phase = 0, pending = 0;
    bool primed = false;
};

//==============================================================================
struct Settings
{
    int rateIndex = 1;                // index into kRates
    int sensitivityIndex = 1;         // index into kSensitivityDbu
    bool externalClock = false;
    double lineUpDbu = 18.0;          // level that 0 dBFS in the session represents
    double depth = 1.0;               // 1 = calibrated, more = exaggerated
    bool noiseOn = true;
};

//==============================================================================
class ConverterModel
{
public:
    Calibration calibration;

    // Allocates and designs everything for all six rates. Not real-time safe.
    void prepare (double hostRateIn)
    {
        hostRate = (int) std::lround (hostRateIn);
        oversampling = 1;
        while (hostRate * oversampling < 352800) oversampling *= 2;
        analogRate = hostRate * oversampling;

        const auto& cal = calibration;
        upTable.design (hostRate, analogRate,
                        cal.passEdge * hostRate, cal.stopEdge * hostRate, cal.stopDb, oversampling);

        maxLatency = 0;
        for (size_t i = 0; i < kRates.size(); ++i)
        {
            auto& p = paths[i];
            const int rate = kRates[i];

            // Total delay must be whole host samples. The decimator runs at
            // analogRate * up, which is hostRate * oversampling * up. The jitter stage
            // adds one analogue-rate sample (up virtual samples), counted as the offset.
            const int g = std::gcd (analogRate, rate);
            p.decimate.design (analogRate, rate, cal.passEdge * rate, cal.stopEdge * rate,
                               cal.stopDb, oversampling * (rate / g), rate / g);
            p.latency = upTable.delayVirtual / oversampling
                      + (p.decimate.delayVirtual + p.decimate.up) / (oversampling * p.decimate.up);

            p.sameRate = rate == hostRate;
            if (! p.sameRate)
            {
                const double lower = (double) std::min (rate, hostRate);
                const int down = rate / std::gcd (rate, hostRate);
                p.restore.design (rate, hostRate, cal.passEdge * lower, cal.stopEdge * lower,
                                  cal.stopDb, down);
                p.latency += p.restore.delayVirtual / down;
            }
            maxLatency = std::max (maxLatency, p.latency);
        }

        int decTaps = 1, resTaps = 1;
        for (const auto& p : paths)
        {
            decTaps = std::max (decTaps, p.decimate.taps);
            resTaps = std::max (resTaps, p.restore.taps);
        }
        for (auto& c : channels)
        {
            c.up.reserve (upTable.taps);
            c.up.setTable (&upTable);
            c.decimate.reserve (decTaps);
            c.restore.reserve (resTaps);
            c.delay.assign ((size_t) maxLatency + 1, 0.0);
        }

        const double wc = std::tan (kPi * std::min (cal.bandwidthHz, 0.42 * analogRate) / analogRate);
        lpGain = wc / (1.0 + wc);
        lpPole = (1.0 - wc) / (1.0 + wc);
        hpPole = std::exp (-2.0 * kPi * cal.couplingHz / analogRate);
        flickerPole = std::exp (-2.0 * kPi * cal.flickerHz / analogRate);
        wanderPole = std::exp (-2.0 * kPi * cal.wanderHz / analogRate);
        slewScale = analogRate / (2.0 * kPi * 1000.0);      // unit sine at 1 kHz gives slope 1

        // 0 dBFS sine has RMS 1/sqrt(2). Spread the audio-band figure over the full band.
        noisePerSample = dbToGain (cal.noiseDbfs) * std::sqrt (0.5)
                       * std::sqrt (0.5 * analogRate / 20000.0);
        flickerDrive = noisePerSample * (1.0 - flickerPole) * std::sqrt (0.5 * analogRate / cal.flickerHz) * 0.12;
        wanderDrive = std::sqrt (1.0 - wanderPole * wanderPole);

        fadeStep = 1.0 / (0.004 * hostRate);
        activeRate = -1;
        apply (settings, true);
        reset();
    }

    void reset()
    {
        for (auto& c : channels) c.clear();
        wander = 0.0;
        fade = 1.0;
    }

    int latencySamples() const { return maxLatency; }
    int currentRate() const { return kRates[(size_t) std::max (0, activeRate)]; }

    // Real-time safe. A sample-rate change mutes for a few milliseconds, as the clock relocks.
    void setSettings (const Settings& s) { apply (s, false); }

    // Stereo in place. Right may equal left's buffer only if channels == 1.
    template <typename Sample>
    void process (Sample* left, Sample* right, int numSamples)
    {
        const int numChannels = right != nullptr ? 2 : 1;

        for (int n = 0; n < numSamples; ++n)
        {
            if (settings.rateIndex != activeRate)
            {
                fade -= fadeStep;
                if (fade <= 0.0) { fade = 0.0; selectRate (settings.rateIndex); }
            }
            else if (fade < 1.0 && --holdSamples <= 0)
            {
                fade = std::min (1.0, fade + fadeStep);
            }

            inputGain += (targetInputGain - inputGain) * 0.002;
            sensGain  += (targetSensGain - sensGain) * 0.002;

            const double in[2] = { (double) left[n], numChannels == 2 ? (double) right[n] : 0.0 };
            double out[2] = {};
            tick (in, out, numChannels);

            left[n] = (Sample) (out[0] * fade);
            if (numChannels == 2) right[n] = (Sample) (out[1] * fade);
        }
    }

    // Read by the interface.
    std::array<std::atomic<float>, 2> peak {};     // converter level, cleared by the reader
    std::atomic<std::uint32_t> overs { 0 };        // count of clipped words

private:
    struct Path
    {
        FilterTable decimate, restore;
        bool sameRate = false;
        int latency = 0;
    };

    struct Channel
    {
        Resampler up, decimate, restore;
        std::vector<double> delay;
        int delayPos = 0;

        double rx1 = 0.0, rx2 = 0.0;          // receiver history, for slope
        double lpX = 0.0, lpY = 0.0;
        double hpX = 0.0, hpY = 0.0;
        double dr1 = 0.0, dr2 = 0.0;          // driver history, for slope
        double jt1 = 0.0, jt2 = 0.0;          // jitter interpolation history
        double flicker = 0.0;
        double word = 0.0;                    // last converted word

        // Host samples computed ahead of time. The host runs at most 4.36 times
        // faster than the converter, so the queue stays short.
        std::array<double, 64> fifo {};
        int fifoRead = 0, queued = 0;
        void queue (double v) { fifo[(size_t) ((fifoRead + queued++) & 63)] = v; }
        double unqueue()
        {
            if (queued == 0) return 0.0;
            const double v = fifo[(size_t) fifoRead];
            fifoRead = (fifoRead + 1) & 63;
            --queued;
            return v;
        }
        Noise noise;

        void clear()
        {
            up.reset(); decimate.reset(); restore.reset();
            std::fill (delay.begin(), delay.end(), 0.0);
            delayPos = 0;
            rx1 = rx2 = lpX = lpY = hpX = hpY = dr1 = dr2 = jt1 = jt2 = flicker = word = 0.0;
            fifoRead = queued = 0;
        }
    };

    void apply (const Settings& s, bool snap)
    {
        settings = s;
        settings.rateIndex = std::clamp (s.rateIndex, 0, (int) kRates.size() - 1);
        settings.sensitivityIndex = std::clamp (s.sensitivityIndex, 0, (int) kSensitivityDbu.size() - 1);

        // Receiver works in volts, 1.0 = +20 dBu sine peak. The switch then sets
        // which level reaches 0 dBFS at the converter.
        targetInputGain = dbToGain (s.lineUpDbu - 20.0);
        targetSensGain = dbToGain (20.0 - kSensitivityDbu[(size_t) settings.sensitivityIndex]);

        if (snap)
        {
            inputGain = targetInputGain;
            sensGain = targetSensGain;
            selectRate (settings.rateIndex);
        }
    }

    void selectRate (int index)
    {
        activeRate = index;
        path = &paths[(size_t) index];
        for (auto& c : channels)
        {
            c.up.reset();
            c.word = 0.0;
            c.fifoRead = c.queued = 0;
            c.decimate.setTable (&path->decimate);
            if (! path->sameRate) c.restore.setTable (&path->restore);
            std::fill (c.delay.begin(), c.delay.end(), 0.0);
        }
        padding = maxLatency - path->latency;
        holdSamples = maxLatency + 1;         // stay muted until the filters have refilled
    }

    // Compresses only above the knee, then meets the rail smoothly.
    double rail (double v) const
    {
        const double knee = calibration.receiverKnee;
        const double a = std::abs (v);
        if (a <= knee) return v;
        const double span = calibration.receiverRail - knee;
        return std::copysign (knee + span * std::tanh ((a - knee) / span), v);
    }

    void tick (const double* in, double* out, int numChannels)
    {
        const auto& cal = calibration;
        const double depth = settings.depth;
        const double jitterRms = settings.externalClock ? cal.jitterExternal : cal.jitterInternal;
        const double wanderRms = settings.externalClock ? cal.wanderExternal : cal.wanderInternal;
        const double crosstalk = dbToGain (cal.crosstalkDb) * depth;
        const double slope = 0.5 * slewScale;

        for (int c = 0; c < numChannels; ++c)
            channels[(size_t) c].up.push (in[c] * inputGain);

        for (int k = 0; k < oversampling; ++k)
        {
            double stage[2] = {}, edge[2] = {};

            for (int c = 0; c < numChannels; ++c)
            {
                auto& ch = channels[(size_t) c];

                // Receiver
                double v = rail (ch.up.pull());
                const double dv = (v - ch.rx2) * slope;
                ch.rx2 = ch.rx1; ch.rx1 = v;
                v += depth * v * v * (cal.receiverH2 + cal.receiverH3 * v + cal.receiverSlew * dv);

                // Bandwidth, then input coupling
                ch.lpY = lpGain * (v + ch.lpX) + lpPole * ch.lpY;
                ch.lpX = v;
                ch.hpY = hpPole * (ch.hpY + ch.lpY - ch.hpX);
                ch.hpX = ch.lpY;

                const double trim = c == 0 ? cal.channelGainErrorDb : -cal.channelGainErrorDb;
                stage[c] = ch.hpY * sensGain * (numChannels == 2 ? 1.0 + trim * 0.115129 : 1.0);
                edge[c] = (stage[c] - ch.dr2) * slope;
            }

            // One clock serves both channels, so its timing error is shared.
            wander = wanderPole * wander + wanderDrive * clockNoise.gaussian();
            const double shift = depth * analogRate
                               * (jitterRms * std::sqrt ((double) analogRate / 352800.0) * clockNoise.gaussian()
                                  + wanderRms * wander);

            for (int c = 0; c < numChannels; ++c)
            {
                auto& ch = channels[(size_t) c];
                double v = stage[c];
                const double dv = edge[c];
                ch.dr2 = ch.dr1; ch.dr1 = v;

                if (numChannels == 2) v += crosstalk * edge[1 - c];

                // Noise is independent of the depth control.
                if (settings.noiseOn)
                {
                    const double w = ch.noise.gaussian();
                    ch.flicker = flickerPole * ch.flicker + flickerDrive * w;
                    v += noisePerSample * ch.noise.gaussian() + ch.flicker;
                }

                // Driver
                v += depth * v * v * (cal.driverH2 + cal.driverH3 * v + cal.driverSlew * dv);

                // A timing error of t seconds moves the sample by t * slope.
                const double moved = ch.jt1 + shift * 0.5 * (v - ch.jt2);
                ch.jt2 = ch.jt1; ch.jt1 = v;

                ch.decimate.push (moved);
                while (ch.decimate.ready())
                {
                    ch.word = convert (ch.decimate.pull(), ch.noise, c);
                    if (! path->sameRate)
                    {
                        // Host samples that fall before this word must be computed first.
                        while (ch.restore.ready()) ch.queue (ch.restore.pull());
                        ch.restore.push (ch.word);
                    }
                }
            }
        }

        for (int c = 0; c < numChannels; ++c)
        {
            auto& ch = channels[(size_t) c];
            double y = ch.word;
            if (! path->sameRate)
            {
                if (ch.queued == 0 && ch.restore.ready()) ch.queue (ch.restore.pull());
                y = ch.unqueue();
            }

            const int size = (int) ch.delay.size();
            ch.delay[(size_t) ch.delayPos] = y;
            int read = ch.delayPos - padding;
            if (read < 0) read += size;
            out[c] = ch.delay[(size_t) read];
            ch.delayPos = (ch.delayPos + 1) % size;
        }
    }

    // Multi-bit level error, dither, 24-bit rounding and clipping.
    double convert (double v, Noise& noise, int channel)
    {
        const auto& cal = calibration;
        v += settings.depth * cal.levelErrorAmount * std::sin (2.0 * kPi * cal.levelErrorCycles * v);

        constexpr double steps = 8388608.0;   // 2^23
        double code = std::floor (v * steps + noise.uniform() + noise.uniform() + 0.5);

        if (code > steps - 1.0 || code < -steps)
        {
            code = std::clamp (code, -steps, steps - 1.0);
            overs.fetch_add (1, std::memory_order_relaxed);
        }

        const double y = code / steps;
        auto& p = peak[(size_t) channel];
        const float a = (float) std::abs (y);
        if (a > p.load (std::memory_order_relaxed)) p.store (a, std::memory_order_relaxed);
        return y;
    }

    Settings settings;
    std::array<Path, 6> paths;
    FilterTable upTable;
    const Path* path = nullptr;
    std::array<Channel, 2> channels { makeChannel (11), makeChannel (29) };
    Noise clockNoise { 47 };

    static Channel makeChannel (std::uint64_t seed) { Channel c; c.noise = Noise (seed); return c; }

    int hostRate = 48000, analogRate = 384000, oversampling = 8;
    int activeRate = -1, maxLatency = 0, padding = 0, holdSamples = 0;
    double inputGain = 1.0, targetInputGain = 1.0, sensGain = 1.0, targetSensGain = 1.0;
    double lpGain = 1.0, lpPole = 0.0, hpPole = 1.0, slewScale = 1.0;
    double noisePerSample = 0.0, flickerPole = 0.0, flickerDrive = 0.0;
    double wander = 0.0, wanderPole = 0.0, wanderDrive = 0.0;
    double fade = 1.0, fadeStep = 0.01;
};
} // namespace fuji
