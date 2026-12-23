// Draws the wallpapers of the distribution, light and dark: an original picture, made only of
// the formulas below.
//
//   g++ -O2 -std=c++20 -fPIC wallpaper.cpp $(pkg-config --cflags --libs Qt6Gui) -o wallpaper
//   ./wallpaper <folder> <width> <height>

#include <QDir>
#include <QImage>
#include <cmath>
#include <thread>
#include <vector>

struct Rgb {
    double r, g, b;
};
static Rgb mix(Rgb a, Rgb b, double t)
{
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}
static Rgb hex(int v)
{
    const auto f = [](int c) {
        return std::pow(c / 255.0, 2.2);
    };
    return {f(v >> 16 & 255), f(v >> 8 & 255), f(v & 255)};
}
static double smooth(double a, double b, double x)
{
    const double t = std::clamp((x - a) / (b - a), 0.0, 1.0);
    return t * t * (3 - 2 * t);
}

/// A sheet of folded silk: everything below its edge, lit from above.
struct Fold {
    double base, slope, amplitude, frequency, phase; // of its upper edge
    Rgb top, bottom; // color at the edge and far below it
    double opacity;
};

static QImage draw(int width, int height, bool dark)
{
    const Rgb skyTop = dark ? hex(0x050B18) : hex(0xDCEBFA);
    const Rgb skyBottom = dark ? hex(0x0B2447) : hex(0xA9CDF2);
    const Rgb glow = dark ? hex(0x1D5FA8) : hex(0xFFFFFF);
    const std::vector<Fold> folds = dark ? std::vector<Fold>{
        {0.40, -0.26, 0.085, 3.4, 0.4, hex(0x2E86D8), hex(0x0A2C5C), 0.55},
        {0.53, -0.20, 0.100, 3.0, 1.7, hex(0x3AA0EE), hex(0x0A2F66), 0.65},
        {0.64, -0.10, 0.095, 3.3, 3.1, hex(0x2C7BD2), hex(0x081F47), 0.75},
        {0.76, 0.02, 0.080, 3.7, 4.4, hex(0x4CC2FF), hex(0x0A2A5E), 0.80},
        {0.88, 0.10, 0.070, 3.1, 5.9, hex(0x1C5CAE), hex(0x050F26), 0.90},
    } : std::vector<Fold>{
        {0.40, -0.26, 0.085, 3.4, 0.4, hex(0xF2F9FF), hex(0x7DB4EA), 0.60},
        {0.53, -0.20, 0.100, 3.0, 1.7, hex(0xCDE6FC), hex(0x4C93DD), 0.70},
        {0.64, -0.10, 0.095, 3.3, 3.1, hex(0x9CCBF6), hex(0x2873C8), 0.78},
        {0.76, 0.02, 0.080, 3.7, 4.4, hex(0x7CC0F8), hex(0x115CB4), 0.82},
        {0.88, 0.10, 0.070, 3.1, 5.9, hex(0x3F95E4), hex(0x0A4793), 0.90},
    };

    QImage image(width, height, QImage::Format_RGB32);
    uchar *const bits = image.bits();
    const qsizetype stride = image.bytesPerLine();
    const auto rows = [&](int from, int to) {
        for (int j = from; j < to; ++j) {
            auto line = reinterpret_cast<QRgb *>(bits + j * stride);
            const double y = (j + 0.5) / height;
            for (int i = 0; i < width; ++i) {
                // The same shape on any screen: x follows the height.
                const double x = 0.5 + (i + 0.5 - width / 2.0) / height * 0.5625;
                Rgb c = mix(skyTop, skyBottom, smooth(0, 1, y));
                const double gx = x - 0.68, gy = (y - 0.30) * 0.8;
                c = mix(c, glow, (dark ? 0.55 : 0.75) * std::exp(-(gx * gx + gy * gy) / 0.055));
                for (const Fold &f : folds) {
                    const double wave = std::sin(x * f.frequency + f.phase) + 0.35 * std::sin(x * f.frequency * 2.1 + f.phase * 1.7);
                    const double edge = f.base + f.slope * (x - 0.5) + f.amplitude * wave;
                    const double depth = y - edge;
                    if (depth < -0.09) {
                        continue;
                    }
                    if (depth < 0) {
                        // Shadow that the fold casts on what is behind it.
                        const double s = std::exp(depth / 0.022) * (dark ? 0.42 : 0.16);
                        c = mix(c, {0, 0.004, 0.02}, s);
                    }
                    // Fine pleats, that open as they fall.
                    const double pleat = 0.5 + 0.5 * std::sin((x * 5.0 - depth * 3.2 + f.phase) * 2.6 + 1.2 * std::sin(x * 4 + f.phase));
                    const double shade = smooth(0, 0.42, depth);
                    Rgb silk = mix(f.top, f.bottom, shade);
                    silk = mix(silk, f.top, 0.45 * pleat * pleat * (1 - shade * 0.6));
                    const double rim = std::exp(-std::max(depth, 0.0) / 0.006) * (dark ? 0.35 : 0.55);
                    silk = mix(silk, {1, 1, 1}, rim * (dark ? 0.45 : 0.8));
                    const double antialias = std::clamp(depth * height + 0.5, 0.0, 1.0);
                    c = mix(c, silk, antialias * (f.opacity + (1 - f.opacity) * shade));
                }
                // One level of noise hides the steps of the gradients.
                const unsigned n = (unsigned(i) * 1973u + unsigned(j) * 9277u) * 26699u;
                const double noise = ((n >> 8 & 1023) / 1023.0 - 0.5) * 1.2;
                const auto out = [noise](double v) {
                    return std::clamp(int(std::pow(std::clamp(v, 0.0, 1.0), 1 / 2.2) * 255 + 0.5 + noise), 0, 255);
                };
                line[i] = qRgb(out(c.r), out(c.g), out(c.b));
            }
        }
    };
    const int count = std::clamp(int(std::thread::hardware_concurrency()) / 2, 1, 12);
    std::vector<std::jthread> threads;
    for (int t = 0; t < count; ++t) {
        threads.emplace_back(rows, height * t / count, height * (t + 1) / count);
    }
    threads.clear();
    return image;
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        return 1;
    }
    const int width = atoi(argv[2]);
    const int height = atoi(argv[3]);
    for (const bool dark : {false, true}) {
        const QString folder = QString::fromLocal8Bit(argv[1]) + (dark ? QStringLiteral("/images_dark") : QStringLiteral("/images"));
        QDir().mkpath(folder);
        if (!draw(width, height, dark).save(folder + QStringLiteral("/%1x%2.jpg").arg(width).arg(height), "JPG", 93)) {
            return 1;
        }
    }
}
