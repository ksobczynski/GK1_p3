#pragma once
#include <QPointF>
#include <QString>
#include <vector>

using Vertex = QPointF;

class BezierCurve {
public:
  std::vector<Vertex> points;
  int degree() const { return int(points.size()) - 1; }

  Vertex point(double t) const;
  Vertex tangent(double t) const;
  bool load(const QString &path);
  bool save(const QString &path) const;
};