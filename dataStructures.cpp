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





ZBuffer::ZBuffer(const int width, const int height) {
    // Resize the vector to have 'height' rows
    this->resize(height);

    // For each row, create a vector of 'width' elements initialized to +infinity
    for (int i = 0; i < height; i++) {
        (*this)[i].resize(width, std::numeric_limits<double>::infinity());
    }
}



img::EasyImage drawZBufferedLines(const Lines2D &lines, const double size, Color background) {

    double xMin = std::numeric_limits<double>::max();
    double xMax = std::numeric_limits<double>::min();
    double yMin = std::numeric_limits<double>::max();
    double yMax = std::numeric_limits<double>::min();

    for (const Line2D &line : lines) {
        xMin = std::min(xMin, std::min(line.p1.x, line.p2.x));
        xMax = std::max(xMax, std::max(line.p1.x, line.p2.x));
        yMin = std::min(yMin, std::min(line.p1.y, line.p2.y));
        yMax = std::max(yMax, std::max(line.p1.y, line.p2.y));
    }

    double xRange = xMax - xMin;
    double yRange = yMax - yMin;
    double maxRange = std::max(xRange, yRange);

    int imageX = static_cast<int>(size * xRange / maxRange);
    int imageY = static_cast<int>(size * yRange / maxRange);
    imageX = std::max(imageX, 1);
    imageY = std::max(imageY, 1);

    img::EasyImage image(imageX, imageY);
    for (int i = 0; i < image.get_height(); i++) {
        for (int j = 0; j < image.get_width(); j++) {
            image(j, i) = img::Color(
                    background.red * 255,
                    background.green * 255,
                    background.blue * 255
            );
        }
    }

    //we initializeren de zBuffer op basis van de lengte en breedte van de image.(in pixels)
    ZBuffer zBuffer(imageX, imageY);

    double d = 0.95 * imageX / xRange;
    double dcx = d * (xMin + xMax) / 2;
    double dcy = d * (yMin + yMax) / 2;
    double dx = imageX / 2 - dcx;
    double dy = imageY / 2 - dcy;


    for (const Line2D &line : lines) {

        int x1 = static_cast<int>(d * line.p1.x + dx);
        int y1 = static_cast<int>(d * line.p1.y + dy);
        int x2 = static_cast<int>(d * line.p2.x + dx);
        int y2 = static_cast<int>(d * line.p2.y + dy);


        x1 = std::min(std::max(x1, 0), imageX - 1);
        y1 = std::min(std::max(y1, 0), imageY - 1);
        x2 = std::min(std::max(x2, 0), imageX - 1);
        y2 = std::min(std::max(y2, 0), imageY - 1);

        //we gebruiken hier een draw_zbuf_line functie die lijnen zal tekenen rekening houdend met de zbuffer.
        image.draw_zbuf_line(zBuffer, x1, y1, line.z1, x2, y2, line.z2, img::Color(
                line.color.red * 255,
                line.color.green * 255,
                line.color.blue * 255));
    }
    return image;
}


