#ifndef CALCULATIONS_HPP
#define CALCULATIONS_HPP

#include <QVector>
#include <QPointF>
#include <QString>

class Calculations
{
public:
    Calculations();
    static QString fraction(qint64 n, qint64 d);
    void reduce2x2Matrix(QVector<QVector<qreal> > m);
    qreal magnitude(qreal x, qreal y);
};

#endif // CALCULATIONS_HPP
