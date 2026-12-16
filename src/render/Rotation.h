#pragma once
#include <QImage>

QImage rotateNaive(const QImage &src, double angle);

QImage rotateShear(const QImage &src, double angle);
