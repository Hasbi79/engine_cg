//
// Created by hassa on 21/03/2025.
//

#include "dataStructures.h"

#include <complex>

#include "cmath"

Matrix Figure::scalefigure(const double scale) {
    Matrix scaleMatrix;

    scaleMatrix(1,1) = scale;
    scaleMatrix(2,2) = scale;
    scaleMatrix(3,3) = scale;
    scaleMatrix(4,4) = 1;

    return  scaleMatrix;
}

Matrix Figure::rotateX(const double angle) {
    Matrix rotateMatrixX;
    const double rad = angle * M_PI / 180.0;
    double cosinusAngle = cos(rad);
    double sinusAngle = sin(rad);
    double minusSinusAngle = -sin(rad);

    rotateMatrixX(1,1) = 1;
    rotateMatrixX(2,2) = cosinusAngle;
    rotateMatrixX(3,3) = cosinusAngle;
    rotateMatrixX(3,2) = minusSinusAngle;
    rotateMatrixX(2,3) = sinusAngle;
    rotateMatrixX(4,4) = 1;

    return rotateMatrixX;
}

Matrix Figure::rotateY(const double angle) {
    Matrix rotateMatrixy;
    const double rad = angle * M_PI / 180.0;
    double cosinusAngle = cos(rad);
    double sinusAngle = sin(rad);
    double minusSinusAngle = -sin(rad);

    rotateMatrixy(1,1) = cosinusAngle;
    rotateMatrixy(1,3) = minusSinusAngle;
    rotateMatrixy(2,2) = 1;
    rotateMatrixy(3,1) = sinusAngle;
    rotateMatrixy(3,3) = cosinusAngle;

    return rotateMatrixy;
}

Matrix Figure::rotateZ(const double angle) {
    Matrix rotateMatrixZ;

    const double rad = angle * M_PI / 180.0;
    double cosinusAngle = cos(rad);
    double sinusAngle = sin(rad);
    double minusSinusAngle = -sin(rad);

    rotateMatrixZ(1,1) = cosinusAngle;
    rotateMatrixZ(1,2) = sinusAngle;
    rotateMatrixZ(2,1) = minusSinusAngle;
    rotateMatrixZ(2,2) = cosinusAngle;
    rotateMatrixZ(3,3) = 1;
    rotateMatrixZ(4,4) = 1;

    return rotateMatrixZ;
}

Matrix Figure::translatie_matrix(const Vector3D &vector) {

    Matrix translatieMatrix;

    translatieMatrix(1,1) = 1;
    translatieMatrix(2,2) = 1;
    translatieMatrix(3,3) = 1;
    translatieMatrix(4,4) = 1;
    translatieMatrix(4,1) = vector.x;
    translatieMatrix(4,2) = vector.y;
    translatieMatrix(4,3) = vector.z;

    return translatieMatrix;
}

Matrix Figure::computeMatrix(const double scale, const double angleX, const double angleY, const double angleZ, const Vector3D &vector, Matrix &eyePoint) {
    return scalefigure(scale) * rotateX(angleX) * rotateY(angleY) * rotateZ(angleZ) * translatie_matrix(vector) * eyePoint;
}

void Figure::applyTransformation(const Matrix &m) {

    for (auto & p: this->points) {
        p = p * m;
    }
}

void applyTransformationToFigures(Figures3D &figures, const Matrix &m) {
    for (auto & fig: figures) {
        fig.applyTransformation(m);
    }
}

Matrix Figure::eyePointTrans(const Vector3D &eyePoint) {

    double theta, phi, r;
    eyePointHelpFunctiontoPolar(eyePoint, theta, phi, r);

    // Maak een identiteitsmatrix
    Matrix V;
    double cosTheta = std::cos(theta);
    double sinTheta = std::sin(theta);
    double cosPhi = std::cos(phi);
    double sinPhi = std::sin(phi);

    V(1,1) = -sinTheta;
    V(1,2) = -cosTheta * cosPhi;
    V(1,3) = cosTheta * sinPhi;

    V(2,1) = cosTheta;
    V(2,2) = -sinTheta * cosPhi;
    V(2,3) = sinTheta * sinPhi;

    V(3,2) = sinPhi;
    V(3,3) = cosPhi;

    V(4,3) = -r;
    V(4,4) = 1;

    return V;

}

void Figure::eyePointHelpFunctiontoPolar(const Vector3D &point, double &theta, double &phi, double &r) {
    // Stap 1: Bereken r
    r = std::sqrt(point.x * point.x + point.y * point.y + point.z * point.z);

    // Stap 2: Bereken θ met atan2 (zorgt ervoor dat de hoek correct wordt berekend)
    theta = std::atan2(point.y, point.x);

    // Stap 3: Bereken φ met acos
    phi = std::acos(point.z / r);

}




// zbuffer init
ZBuffer::ZBuffer(const int width, const int height) {
    // Verify width and height are positive
    if (width <= 0 || height <= 0) {
        std::cerr << "Invalid ZBuffer dimensions: " << width << "x" << height << std::endl;
        // Initialize with minimum valid size
        this->resize(1);
        (*this)[0].resize(1, std::numeric_limits<double>::infinity());
        return;
    }

    // Resize the vector to have 'height' rows
    this->resize(height); // heigtt is aantal rijen width kolom

    // For each row, create a vector of 'width' elements initialized to +infinity
    for (int i = 0; i < height; i++) {
        (*this)[i].resize(width, std::numeric_limits<double>::infinity());
    }
}



