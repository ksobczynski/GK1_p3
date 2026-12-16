#include "ui/CanvasWidget.h"
#include "render/Rotation.h"
#include <QMouseEvent>
#include <QPainter>
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>

namespace {
constexpr int CurveSamples = 500;
constexpr double PointRadius = 5.0;
constexpr double PickRadius = 8.0;
constexpr double Margin = 20.0;
constexpr int MaxImageSide = 300;
constexpr double Pi = 3.14159265358979323846;
constexpr int FrameMs = 16;
constexpr double MoveStep = 3.0;
constexpr double MaxDt = 0.01;
constexpr double SpinStep = 2.0 * Pi / 180.0;

QImage makeCheckerboard(int cells = 8, int cell = 25) {
  QImage img(cells * cell, cells * cell, QImage::Format_ARGB32_Premultiplied);
  for (int y = 0; y < img.height(); ++y) {
    auto *line = reinterpret_cast<QRgb *>(img.scanLine(y));
    for (int x = 0; x < img.width(); ++x)
      line[x] = ((x / cell + y / cell) % 2 == 0) ? qRgb(0, 0, 0)
                                                 : qRgb(255, 255, 255);
  }
  return img;
}

QImage toGray(QImage img) {
  for (int y = 0; y < img.height(); ++y) {
    auto *line = reinterpret_cast<QRgb *>(img.scanLine(y));
    for (int x = 0; x < img.width(); ++x) {
      const QRgb c = line[x];
      const int g = qGray(c);
      line[x] = qRgba(g, g, g, qAlpha(c));
    }
  }
  return img;
}
} // namespace

CanvasWidget::CanvasWidget(QWidget *parent) : QWidget(parent) {
  setMinimumSize(400, 300);
  timer.setInterval(FrameMs);
  connect(&timer, &QTimer::timeout, this, &CanvasWidget::tick);
  source = makeCheckerboard();
  rebuildDisplayed();
}

void CanvasWidget::generate(int count) {
  auto *rng = QRandomGenerator::global();
  const double w = qMax(1.0, width() - 2 * Margin);
  const double h = qMax(1.0, height() - 2 * Margin);

  curve.points.clear();
  for (int i = 0; i < count; ++i)
    curve.points.emplace_back(Margin + rng->bounded(w),
                              Margin + rng->bounded(h));

  dragged = -1;
  resetMotion();
  update();
}

void CanvasWidget::setPolylineVisible(bool visible) {
  polylineVisible = visible;
  if (!visible)
    dragged = -1;
  update();
}

bool CanvasWidget::loadPolyline(const QString &path) {
  if (!curve.load(path))
    return false;
  dragged = -1;
  resetMotion();
  update();
  return true;
}

bool CanvasWidget::savePolyline(const QString &path) const {
  return curve.save(path);
}

bool CanvasWidget::loadImage(const QString &path) {
  QImage img;
  if (!img.load(path))
    return false;

  if (img.width() > MaxImageSide || img.height() > MaxImageSide)
    img = img.scaled(MaxImageSide, MaxImageSide, Qt::KeepAspectRatio,
                     Qt::SmoothTransformation);

  setImage(img);
  return true;
}

void CanvasWidget::setImage(const QImage &img) {
  source = img.convertToFormat(QImage::Format_ARGB32_Premultiplied);
  rebuildDisplayed();
}

void CanvasWidget::setGray(bool g) {
  gray = g;
  rebuildDisplayed();
}

void CanvasWidget::rebuildDisplayed() {
  displayed = gray ? toGray(source) : source;
  update();
}

void CanvasWidget::setMode(Mode m) {
  mode = m;
  if (mode == Mode::MoveOnCurve)
    spin = 0.0;
  update();
}

void CanvasWidget::setFiltered(bool f) {
  filtered = f;
  update();
}

void CanvasWidget::resetMotion() {
  t = 0.0;
  direction = 1;
}

void CanvasWidget::tick() {
  if (mode == Mode::Rotate) {
    spin = std::remainder(spin + SpinStep, 2.0 * Pi);
  } else if (curve.points.size() >= 2) {

    const Vertex d = curve.tangent(t);
    const double speed = std::hypot(d.x(), d.y());
    const double dt = speed > 1e-9 ? std::min(MoveStep / speed, MaxDt) : MaxDt;
    t += direction * dt;
    if (t >= 1.0) {
      t = 1.0;
      direction = -1;
    } else if (t <= 0.0) {
      t = 0.0;
      direction = 1;
    }
  }
  update();
}

double CanvasWidget::tangentAngle() {
  const Vertex d = curve.tangent(t);
  if (QPointF::dotProduct(d, d) > 1e-12)
    lastTangent = std::atan2(d.y(), d.x());
  return lastTangent;
}

void CanvasWidget::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  p.fillRect(rect(), Qt::white);

  const auto &pts = curve.points;

  if (!pts.empty()) {
    if (polylineVisible) {
      p.setPen(QPen(Qt::cyan, 1));
      p.drawPolyline(pts.data(), int(pts.size()));
    }

    QPolygonF poly;
    poly.reserve(CurveSamples + 1);
    for (int i = 0; i <= CurveSamples; ++i)
      poly << curve.point(double(i) / CurveSamples);
    p.setPen(QPen(Qt::black, 1.5));
    p.drawPolyline(poly);
  }

  if (!displayed.isNull()) {
    QPointF center = rect().center();
    double angle = spin;
    if (!pts.empty()) {
      center = curve.point(t);
      angle += tangentAngle();
    }
    const QImage rotated = filtered ? rotateShear(displayed, angle)
                                    : rotateNaive(displayed, angle);
    const QPointF topLeft =
        center - QPointF(rotated.width() / 2.0, rotated.height() / 2.0);
    p.drawImage(topLeft.toPoint(), rotated);
  }

  if (!pts.empty() && polylineVisible) {
    p.setPen(Qt::NoPen);
    p.setBrush(Qt::red);
    for (const auto &v : pts)
      p.drawEllipse(v, PointRadius, PointRadius);
  }
}

void CanvasWidget::mousePressEvent(QMouseEvent *e) {
  if (e->button() != Qt::LeftButton || !polylineVisible)
    return;

  double best = PickRadius * PickRadius;
  dragged = -1;
  for (int i = 0; i < int(curve.points.size()); ++i) {
    QPointF d = curve.points[i] - e->position();
    double d2 = QPointF::dotProduct(d, d);
    if (d2 <= best) {
      best = d2;
      dragged = i;
    }
  }
}

void CanvasWidget::mouseMoveEvent(QMouseEvent *e) {
  if (dragged < 0)
    return;
  QPointF pos = e->position();
  curve.points[dragged] = {qBound(0.0, pos.x(), double(width())),
                           qBound(0.0, pos.y(), double(height()))};
  update();
}

void CanvasWidget::mouseReleaseEvent(QMouseEvent *e) {
  if (e->button() == Qt::LeftButton)
    dragged = -1;
}
