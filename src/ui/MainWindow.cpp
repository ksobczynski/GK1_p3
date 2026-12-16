#include "ui/MainWindow.h"
#include "render/Gradient.h"
#include "ui/CanvasWidget.h"
#include <QCheckBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
  canvas = new CanvasWidget;

  auto *title = new QLabel("Bezier's curve");
  QFont f = title->font();
  f.setPointSize(f.pointSize() + 4);
  title->setFont(f);

  auto *count = new QSpinBox;
  count->setRange(2, 100);
  count->setValue(10);

  auto *generate = new QPushButton("Generate");
  auto *visible = new QCheckBox("Visible polyline");
  visible->setChecked(true);

  auto *form = new QFormLayout;
  form->addRow("Number of points:", count);

  auto *loadPoly = new QPushButton("Load");
  auto *savePoly = new QPushButton("Save");
  auto *polyButtons = new QHBoxLayout;
  polyButtons->addWidget(loadPoly);
  polyButtons->addWidget(savePoly);

  auto *preview = new QLabel;
  preview->setFixedSize(64, 64);
  preview->setAlignment(Qt::AlignCenter);

  auto *loadImage = new QPushButton("Load");
  auto *generateImage = new QPushButton("Generate");
  auto *grayBox = new QCheckBox("Gray colors");

  auto *imageRight = new QVBoxLayout;
  imageRight->addWidget(loadImage);
  imageRight->addWidget(generateImage);
  imageRight->addWidget(grayBox);

  auto *imageGroup = new QGroupBox("Image");
  auto *imageLayout = new QHBoxLayout(imageGroup);
  imageLayout->addWidget(preview);
  imageLayout->addLayout(imageRight);

  auto *legend = new QGroupBox("Strips");
  auto *legendLayout = new QGridLayout(legend);
  legendLayout->setVerticalSpacing(0);
  const QImage gradient = makeGradientImage();
  const int stripHeight = gradient.height() / 12;
  const char *spaceNames[] = {"RGB", "HSV", "OKLab", "Lab"};
  for (int i = 0; i < 12; ++i) {
    auto *name = new QLabel(
        QString("%1 %2").arg(QChar("RGB"[i / 4])).arg(spaceNames[i % 4]));
    QFont nameFont = name->font();
    nameFont.setPixelSize(11);
    name->setFont(nameFont);
    auto *strip = new QLabel;
    strip->setPixmap(QPixmap::fromImage(
        gradient.copy(0, i * stripHeight, gradient.width(), stripHeight)
            .scaled(120, 14)));
    legendLayout->addWidget(name, i, 0);
    legendLayout->addWidget(strip, i, 1);
  }
  legend->hide();

  auto *naive = new QRadioButton("Naive");
  auto *filtering = new QRadioButton("With filtering");
  naive->setChecked(true);
  auto *rotGroup = new QGroupBox("Rotating");
  auto *rotLayout = new QVBoxLayout(rotGroup);
  rotLayout->addWidget(naive);
  rotLayout->addWidget(filtering);

  auto *rotation = new QRadioButton("Rotation");
  auto *moving = new QRadioButton("Moving on the curve");
  moving->setChecked(true);
  auto *animGroup = new QGroupBox("Animation");
  auto *animLayout = new QVBoxLayout(animGroup);
  animLayout->addWidget(rotation);
  animLayout->addWidget(moving);

  auto *startBtn = new QPushButton("Start");
  auto *stopBtn = new QPushButton("Stop");
  auto *animButtons = new QHBoxLayout;
  animButtons->addWidget(startBtn);
  animButtons->addWidget(stopBtn);

  auto *panel = new QVBoxLayout;
  panel->addWidget(title);
  panel->addLayout(form);
  panel->addWidget(generate);
  panel->addWidget(visible);
  panel->addLayout(polyButtons);
  panel->addWidget(imageGroup);
  panel->addWidget(legend);
  panel->addWidget(rotGroup);
  panel->addWidget(animGroup);
  panel->addLayout(animButtons);
  panel->addStretch();

  auto *panelWidget = new QWidget;
  panelWidget->setLayout(panel);
  panelWidget->setFixedWidth(230);

  auto *central = new QWidget;
  auto *row = new QHBoxLayout(central);
  row->addWidget(panelWidget);
  row->addWidget(canvas, 1);
  setCentralWidget(central);
  resize(1100, 650);

  auto updatePreview = [this, preview] {
    preview->setPixmap(QPixmap::fromImage(canvas->image())
                           .scaled(preview->size(), Qt::KeepAspectRatio,
                                   Qt::SmoothTransformation));
  };
  updatePreview();

  connect(generate, &QPushButton::clicked, this,
          [this, count] { canvas->generate(count->value()); });

  connect(visible, &QCheckBox::toggled, canvas,
          &CanvasWidget::setPolylineVisible);

  connect(loadPoly, &QPushButton::clicked, this, [this] {
    const QString path = QFileDialog::getOpenFileName(
        this, "Load a polyline", "data", "Text files (*.txt);;All files (*)");
    if (path.isEmpty())
      return;
    if (!canvas->loadPolyline(path))
      QMessageBox::warning(this, "Error",
                           "Nie udało się wczytać pliku.\nFormat: \"x y\" w "
                           "każdym wierszu, co najmniej 2 punkty.");
  });

  connect(savePoly, &QPushButton::clicked, this, [this] {
    if (!canvas->hasCurve()) {
      QMessageBox::information(this, "Save", "Brak łamanej do zapisania.");
      return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, "Save the polyline", "data/polyline.txt", "Text files (*.txt)");
    if (path.isEmpty())
      return;
    if (!canvas->savePolyline(path))
      QMessageBox::warning(this, "Error", "Nie udało się zapisać pliku.");
  });

  connect(loadImage, &QPushButton::clicked, this, [this, updatePreview, legend] {
    const QString path = QFileDialog::getOpenFileName(
        this, "Load an image", "data",
        "Images (*.png *.jpg *.jpeg *.bmp);;All files (*)");
    if (path.isEmpty())
      return;
    if (!canvas->loadImage(path)) {
      QMessageBox::warning(this, "Error", "Nie udało się wczytać obrazu.");
      return;
    }
    updatePreview();
    legend->hide();
  });

  connect(generateImage, &QPushButton::clicked, this, [this, updatePreview, legend] {
    canvas->setImage(makeGradientImage());
    updatePreview();
    legend->show();
  });

  connect(grayBox, &QCheckBox::toggled, this, [this, updatePreview](bool on) {
    canvas->setGray(on);
    updatePreview();
  });

  connect(filtering, &QRadioButton::toggled, canvas,
          &CanvasWidget::setFiltered);

  connect(rotation, &QRadioButton::toggled, this, [this](bool on) {
    canvas->setMode(on ? CanvasWidget::Mode::Rotate
                       : CanvasWidget::Mode::MoveOnCurve);
  });

  connect(startBtn, &QPushButton::clicked, canvas, &CanvasWidget::start);
  connect(stopBtn, &QPushButton::clicked, canvas, &CanvasWidget::stop);
}
