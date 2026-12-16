#pragma once
#include "model/BezierCurve.h"
#include <QImage>
#include <QTimer>
#include <QWidget>

class CanvasWidget : public QWidget {
  Q_OBJECT
public:
  enum class Mode { MoveOnCurve, Rotate };

  explicit CanvasWidget(QWidget *parent = nullptr);

  void generate(int count);
  void setPolylineVisible(bool visible);

  bool loadPolyline(const QString &path);
  bool savePolyline(const QString &path) const;
  bool hasCurve() const { return !curve.points.empty(); }

  bool loadImage(const QString &path);
  void setImage(const QImage &img);
  void setGray(bool gray);
  const QImage &image() const { return displayed; }

  void setMode(Mode m);
  void setFiltered(bool f);
  void start() { timer.start(); }
  void stop() { timer.stop(); }

protected:
  void paintEvent(QPaintEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;

private:
  void rebuildDisplayed();
  void resetMotion();
  void tick();
  double tangentAngle();

  BezierCurve curve;
  bool polylineVisible = true;
  int dragged = -1;

  QImage source;
  QImage displayed;
  bool gray = false;

  QTimer timer;
  Mode mode = Mode::MoveOnCurve;
  bool filtered = false;
  double t = 0.0;
  int direction = 1;
  double spin = 0.0;
  double lastTangent = 0.0;
};
