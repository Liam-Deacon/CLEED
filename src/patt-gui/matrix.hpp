#ifndef MATRIX_HPP
#define MATRIX_HPP

#include <QVector>

class Matrix2x2
{
public:
    Matrix2x2();
    ~Matrix2x2();
    qreal determinant() const { return m[0][0] * m[1][1] - m[0][1] * m[1][0]; }
    QVector<QVector <qreal> > m;
};

#endif // MATRIX_HPP
