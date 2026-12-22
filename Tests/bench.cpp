// Offline bench for ConverterModel. Writes raw float64 output for analysis:
//   bench <hostRate> <rateIndex> <sensIndex> <ext> <lineUp> <depth> <noise> <signal> <dBFS> <freq> <freq2> <n> <out>
// signal: sine | twin | impulse | silence | leftonly
#include "../Source/ConverterModel.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

int main (int argc, char** argv)
{
    if (argc < 14) { std::puts ("see header for usage"); return 2; }
    const double hostRate = std::atof (argv[1]);
    fuji::Settings s;
    s.rateIndex = std::atoi (argv[2]);
    s.sensitivityIndex = std::atoi (argv[3]);
    s.externalClock = std::atoi (argv[4]) != 0;
    s.lineUpDbu = std::atof (argv[5]);
    s.depth = std::atof (argv[6]);
    s.noiseOn = std::atoi (argv[7]) != 0;
    const std::string signal = argv[8];
    const double amp = fuji::dbToGain (std::atof (argv[9]));
    const double f1 = std::atof (argv[10]), f2 = std::atof (argv[11]);
    const int n = std::atoi (argv[12]);

    auto model = std::make_unique<fuji::ConverterModel>();
    const auto t0 = std::chrono::steady_clock::now();
    model->setSettings (s);
    model->prepare (hostRate);
    const auto t1 = std::chrono::steady_clock::now();

    std::vector<double> l ((size_t) n), r ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        double v = 0.0;
        if (signal == "impulse")      v = i == 0 ? amp : 0.0;
        else if (signal == "twin")    v = 0.5 * amp * (std::sin (2 * fuji::kPi * f1 * i / hostRate) + std::sin (2 * fuji::kPi * f2 * i / hostRate));
        else if (signal != "silence") v = amp * std::sin (2 * fuji::kPi * f1 * i / hostRate);
        l[(size_t) i] = v;
        r[(size_t) i] = signal == "leftonly" ? 0.0 : v;
    }
    for (int i = 0; i < n; i += 256)
        model->process (l.data() + i, r.data() + i, std::min (256, n - i));
    const auto t2 = std::chrono::steady_clock::now();

    std::FILE* f = std::fopen (argv[13], "wb");
    std::fwrite (l.data(), 8, l.size(), f);
    std::fwrite (r.data(), 8, r.size(), f);
    std::fclose (f);
    const auto ms = [] (auto a, auto b) { return std::chrono::duration<double, std::milli> (b - a).count(); };
    std::printf ("%d %u %.1f %.2f\n", model->latencySamples(), model->overs.load(), ms (t0, t1),
                 100.0 * ms (t1, t2) / (1000.0 * n / hostRate));
}
