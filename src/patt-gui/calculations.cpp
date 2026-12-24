#include "calculations.hpp"
#include <math.h>

Calculations::Calculations()
{
}


/* n/d as short as possible, for example 2/-4 = "-1/2" and 6/3 = "2" */
QString Calculations::fraction(qint64 n, qint64 d)
{
    qint64 divisor = qAbs(d), rest = qAbs(n) % divisor;
    while (rest != 0)
    {
        const qint64 next = divisor % rest;
        divisor = rest;
        rest = next;
    }
    if (d < 0)
        divisor = -divisor;
    const QString text = QString::number(n / divisor);
    return d == divisor ? text : text + "/" + QString::number(d / divisor);
}


void Calculations::reduce2x2Matrix(QVector<QVector<qreal> > m)
{
    QVector<QVector<qreal> > K;
    K.resize(2);
    K[0].resize(2);
    K[1].resize(2);

    K[0][0] = m[0][0] - (m[1][0]*m[0][1]/m[1][1]);
    K[0][1] = m[1][1] - (m[0][1]*m[1][0]/m[0][0]);
    K[1][0] = m[0][1] - (m[1][1]*m[0][0]/m[1][0]);
    K[1][1] = m[1][0] - (m[0][0]*m[1][1]/m[0][1]);

    m[0][0] = K[0][0];
    m[0][1] = K[0][1];
    m[1][0] = K[1][0];
    m[1][1] = K[1][1];
}


qreal Calculations::magnitude(qreal x, qreal y)
{
    return sqrt(x*x + y*y);
}
