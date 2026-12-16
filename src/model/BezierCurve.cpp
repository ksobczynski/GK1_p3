#include "BezierCurve.h"
#include <QFile>
#include <QTextStream>
#include <cmath>

Vertex BezierCurve::point(double t) const {
  const int n = degree();
  if (n < 0)
    return {};
  Vertex result(0, 0);
  double binom = 1.0;
  for (int i = 0; i <= n; i++) {
    double b = binom * std::pow(t, i) * std::pow(1.0 - t, n - i);
    result += b * points[i];
    binom = binom * (n - i) / (i + 1);
  }
  return result;
}
Vertex BezierCurve::tangent(double t) const {
  const int n = degree();
  if (n < 1)
    return {};

  const int m = n - 1;
  Vertex result(0, 0);
  double binom = 1.0;
  for (int i = 0; i <= m; ++i) {
    double b = binom * std::pow(t, i) * std::pow(1.0 - t, m - i);
    result += b * (points[i + 1] - points[i]);
    binom = binom * (m - i) / (i + 1);
  }
  return n * result;
}
bool BezierCurve::load(const QString &path) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    return false;

  std::vector<Vertex> loaded;
  QTextStream in(&file);
  while (!in.atEnd()) {
    const QString line = in.readLine().simplified();
    if (line.isEmpty())
      continue;

    const QStringList parts = line.split(' ');
    if (parts.size() != 2)
      return false;

    bool okX = false, okY = false;
    const double x = parts[0].toDouble(&okX);
    const double y = parts[1].toDouble(&okY);
    if (!okX || !okY || !std::isfinite(x) || !std::isfinite(y))
      return false;

    loaded.emplace_back(x, y);
  }
  if (loaded.size() < 2)
    return false;

  points = std::move(loaded);
  return true;
}

bool BezierCurve::save(const QString &path) const {
  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    return false;

  QTextStream out(&file);
  for (const auto &p : points)
    out << p.x() << ' ' << p.y() << '\n';
  out.flush();
  return out.status() == QTextStream::Ok;
}
