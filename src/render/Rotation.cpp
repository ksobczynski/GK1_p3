#include "render/Rotation.h"
#include <cmath>

namespace {
constexpr double Pi = 3.14159265358979323846;

QImage transparentImage(int w, int h) {
  QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
  img.fill(Qt::transparent);
  return img;
}

QSize rotatedBounds(int w, int h, double angle) {
  const double c = std::abs(std::cos(angle)), s = std::abs(std::sin(angle));
  return {int(std::ceil(w * c + h * s - 1e-9)),
          int(std::ceil(w * s + h * c - 1e-9))};
}

inline QRgb lerp(QRgb p0, QRgb p1, double f) {
  auto mix = [f](int a, int b) { return int(a + (b - a) * f + 0.5); };
  return qRgba(mix(qRed(p0), qRed(p1)), mix(qGreen(p0), qGreen(p1)),
               mix(qBlue(p0), qBlue(p1)), mix(qAlpha(p0), qAlpha(p1)));
}

QImage rotate90(const QImage &src) {
  const int w = src.width(), h = src.height();
  QImage dst = transparentImage(h, w);
  for (int y = 0; y < w; ++y) {
    auto *out = reinterpret_cast<QRgb *>(dst.scanLine(y));
    for (int x = 0; x < h; ++x)
      out[x] = reinterpret_cast<const QRgb *>(src.constScanLine(h - 1 - x))[y];
  }
  return dst;
}

QImage shearX(const QImage &src, double a) {
  const int w = src.width(), h = src.height();
  const int outW = w + int(std::ceil(std::abs(a) * h)) + 2;
  QImage dst = transparentImage(outW, h);

  for (int y = 0; y < h; ++y) {
    const auto *in = reinterpret_cast<const QRgb *>(src.constScanLine(y));
    auto *out = reinterpret_cast<QRgb *>(dst.scanLine(y));
    const double shift = a * (y + 0.5 - h / 2.0);
    const double sx0 = 0.5 - outW / 2.0 - shift + w / 2.0 - 0.5;
    const int base = int(std::floor(sx0));
    const double f = sx0 - base;

    for (int x = 0; x < outW; ++x) {
      const int i0 = base + x, i1 = i0 + 1;
      const QRgb p0 = (i0 >= 0 && i0 < w) ? in[i0] : 0;
      const QRgb p1 = (i1 >= 0 && i1 < w) ? in[i1] : 0;
      out[x] = lerp(p0, p1, f);
    }
  }
  return dst;
}

QImage shearY(const QImage &src, double b) {
  const int w = src.width(), h = src.height();
  const int outH = h + int(std::ceil(std::abs(b) * w)) + 2;
  QImage dst = transparentImage(w, outH);

  for (int x = 0; x < w; ++x) {
    const double shift = b * (x + 0.5 - w / 2.0);
    const double sy0 = 0.5 - outH / 2.0 - shift + h / 2.0 - 0.5;
    const int base = int(std::floor(sy0));
    const double f = sy0 - base;

    for (int y = 0; y < outH; ++y) {
      const int i0 = base + y, i1 = i0 + 1;
      const QRgb p0 =
          (i0 >= 0 && i0 < h)
              ? reinterpret_cast<const QRgb *>(src.constScanLine(i0))[x]
              : 0;
      const QRgb p1 =
          (i1 >= 0 && i1 < h)
              ? reinterpret_cast<const QRgb *>(src.constScanLine(i1))[x]
              : 0;
      reinterpret_cast<QRgb *>(dst.scanLine(y))[x] = lerp(p0, p1, f);
    }
  }
  return dst;
}
} // namespace

QImage rotateNaive(const QImage &src, double angle) {
  const int w = src.width(), h = src.height();
  const double c = std::cos(angle), s = std::sin(angle);

  const QSize out = rotatedBounds(w, h, angle);
  const int outW = out.width(), outH = out.height();
  QImage dst = transparentImage(outW, outH);

  const double srcCx = w / 2.0, srcCy = h / 2.0;
  const double dstCx = outW / 2.0, dstCy = outH / 2.0;

  for (int y = 0; y < outH; ++y) {
    auto *row = reinterpret_cast<QRgb *>(dst.scanLine(y));
    const double dy = y + 0.5 - dstCy;
    for (int x = 0; x < outW; ++x) {
      const double dx = x + 0.5 - dstCx;

      const double sx = c * dx + s * dy + srcCx;
      const double sy = -s * dx + c * dy + srcCy;

      const int ix = int(std::floor(sx));
      const int iy = int(std::floor(sy));
      if (ix < 0 || iy < 0 || ix >= w || iy >= h)
        continue;

      row[x] = reinterpret_cast<const QRgb *>(src.constScanLine(iy))[ix];
    }
  }
  return dst;
}

QImage rotateShear(const QImage &src, double angle) {
  const int k = int(std::lround(angle / (Pi / 2)));
  const double r = angle - k * (Pi / 2);

  QImage img = src;
  for (int i = 0; i < ((k % 4) + 4) % 4; ++i)
    img = rotate90(img);

  const double a = -std::tan(r / 2);
  const double b = std::sin(r);
  img = shearX(shearY(shearX(img, a), b), a);

  const QSize out = rotatedBounds(src.width(), src.height(), angle);
  return img.copy((img.width() - out.width()) / 2,
                  (img.height() - out.height()) / 2, out.width(), out.height());
}
