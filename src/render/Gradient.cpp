#include "render/Gradient.h"
#include <QColor>
#include <algorithm>
#include <array>
#include <cmath>

namespace {
constexpr int Width = 300;
constexpr int StripHeight = 25;

enum class ColorSpace { RGB, HSV, OKLab, Lab };

using Vec3 = std::array<double, 3>;
using Mat3 = std::array<Vec3, 3>;

constexpr Mat3 RgbToXyz{{{0.4124564, 0.3575761, 0.1804375},
                         {0.2126729, 0.7151522, 0.0721750},
                         {0.0193339, 0.1191920, 0.9503041}}};
constexpr Mat3 XyzToRgb{{{3.2404542, -1.5371385, -0.4985314},
                         {-0.9692660, 1.8760108, 0.0415560},
                         {0.0556434, -0.2040259, 1.0572252}}};
constexpr Vec3 WhiteD65{0.95047, 1.0, 1.08883};

constexpr Mat3 RgbToLms{{{0.4122214708, 0.5363325363, 0.0514459929},
                         {0.2119034982, 0.6806995451, 0.1073969566},
                         {0.0883024619, 0.2817188376, 0.6299787005}}};
constexpr Mat3 LmsToOklab{{{0.2104542553, 0.7936177850, -0.0040720468},
                           {1.9779984951, -2.4285922050, 0.4505937099},
                           {0.0259040371, 0.7827717662, -0.8086757660}}};
constexpr Mat3 OklabToLms{{{1.0, 0.3963377774, 0.2158037573},
                           {1.0, -0.1055613458, -0.0638541728},
                           {1.0, -0.0894841775, -1.2914855480}}};
constexpr Mat3 LmsToRgb{{{4.0767416621, -3.3077115913, 0.2309699292},
                         {-1.2684380046, 2.6097574011, -0.3413193965},
                         {-0.0041960863, -0.7034186147, 1.7076147010}}};

Vec3 mul(const Mat3 &m, const Vec3 &v) {
  Vec3 r{};
  for (int i = 0; i < 3; ++i)
    r[i] = m[i][0] * v[0] + m[i][1] * v[1] + m[i][2] * v[2];
  return r;
}

double lerp(double a, double b, double t) { return a + (b - a) * t; }

Vec3 lerp(const Vec3 &a, const Vec3 &b, double t) {
  return {lerp(a[0], b[0], t), lerp(a[1], b[1], t), lerp(a[2], b[2], t)};
}

Vec3 toLinear(Vec3 c) {
  for (double &v : c)
    v = v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
  return c;
}

Vec3 fromLinear(Vec3 c) {
  for (double &v : c)
    v = v <= 0.0031308 ? v * 12.92 : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
  return c;
}

constexpr double Delta = 6.0 / 29.0;

Vec3 rgbToLab(const Vec3 &rgb) {
  Vec3 f = mul(RgbToXyz, toLinear(rgb));
  for (int i = 0; i < 3; ++i) {
    const double v = f[i] / WhiteD65[i];
    f[i] = v > Delta * Delta * Delta ? std::cbrt(v)
                                     : v / (3 * Delta * Delta) + 4.0 / 29.0;
  }
  return {116 * f[1] - 16, 500 * (f[0] - f[1]), 200 * (f[1] - f[2])};
}

Vec3 labToRgb(const Vec3 &lab) {
  const double fy = (lab[0] + 16) / 116;
  Vec3 xyz{fy + lab[1] / 500, fy, fy - lab[2] / 200};
  for (int i = 0; i < 3; ++i) {
    const double f = xyz[i];
    xyz[i] = WhiteD65[i] *
             (f > Delta ? f * f * f : 3 * Delta * Delta * (f - 4.0 / 29.0));
  }
  return fromLinear(mul(XyzToRgb, xyz));
}

Vec3 rgbToOklab(const Vec3 &rgb) {
  Vec3 lms = mul(RgbToLms, toLinear(rgb));
  for (double &v : lms)
    v = std::cbrt(v);
  return mul(LmsToOklab, lms);
}

Vec3 oklabToRgb(const Vec3 &lab) {
  Vec3 lms = mul(OklabToLms, lab);
  for (double &v : lms)
    v = v * v * v;
  return fromLinear(mul(LmsToRgb, lms));
}

QRgb toPixel(const Vec3 &c) {
  auto byte = [](double v) {
    return static_cast<int>(std::lround(std::clamp(v, 0.0, 1.0) * 255));
  };
  return qRgb(byte(c[0]), byte(c[1]), byte(c[2]));
}

QRgb mixWithWhite(const Vec3 &color, double t, ColorSpace space) {
  constexpr Vec3 white{1, 1, 1};
  switch (space) {
  case ColorSpace::RGB:
    break;
  case ColorSpace::HSV: {
    const QColor c = QColor::fromRgbF(color[0], color[1], color[2]);
    return QColor::fromHsvF(c.hsvHueF(), lerp(c.hsvSaturationF(), 0, t),
                            lerp(c.valueF(), 1, t))
        .rgb();
  }
  case ColorSpace::Lab:
    return toPixel(labToRgb(lerp(rgbToLab(color), rgbToLab(white), t)));
  case ColorSpace::OKLab:
    return toPixel(oklabToRgb(lerp(rgbToOklab(color), rgbToOklab(white), t)));
  }
  return toPixel(lerp(color, white, t));
}
} // namespace

QImage makeGradientImage() {
  constexpr ColorSpace spaces[] = {ColorSpace::RGB, ColorSpace::HSV,
                                   ColorSpace::OKLab, ColorSpace::Lab};
  QImage img(Width, 12 * StripHeight, QImage::Format_ARGB32_Premultiplied);
  for (int strip = 0; strip < 12; ++strip) {
    Vec3 color{};
    color[strip / 4] = 1.0;
    for (int x = 0; x < Width; ++x) {
      const QRgb c = mixWithWhite(color, x / (Width - 1.0), spaces[strip % 4]);
      for (int y = 0; y < StripHeight; ++y)
        reinterpret_cast<QRgb *>(img.scanLine(strip * StripHeight + y))[x] = c;
    }
  }
  return img;
}
