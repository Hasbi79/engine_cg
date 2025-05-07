//
// Created by hassa on 21/03/2025.
//

#ifndef L2D_H
#define L2D_H


#include "vector"
#include "gegevenClasses/easy_image.h"
#include "gegevenClasses/vector3d.h"
#include "list"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class Color{
public:
    double red;
    double green;
    double blue;
};

class Point2D{
public:
    double x;
    double y;
};

class Line2D{
public:
    Point2D p1;
    Point2D p2;
    Color color;

    double z1;
    double z2;
};

using Lines2D = std::vector<Line2D>;

struct Face {
    std::vector<int> point_indexes;

    // Voeg deze constructor toe:
    Face() = default;

    Face(const std::vector<int>& indexes)
            : point_indexes(indexes) {}
};

class  Figure;
typedef std::vector<Figure> Figures3D;

class Figure
{
public:
    std::vector<Vector3D> points;
    std::vector<Face> faces;
    Color ambientReflection;

    Matrix scalefigure(const double scale);

    Matrix rotateX(const double angle);
    Matrix rotateY(const double angle);
    Matrix rotateZ(const double angle);

    Matrix translatie_matrix( const Vector3D & vector);

    void applyTransformation(const Matrix &m);

    Matrix computeMatrix(const double scale, const double angleX, const double angleY, const double angleZ,
                                 const Vector3D &vector,Matrix& eyePoint);

    Matrix eyePointTrans(const Vector3D& eyePoint);
    static void eyePointHelpFunctiontoPolar( const Vector3D &point, double &theta, double &phi, double &r);


};

//datastructuur voor zbuffer
class ZBuffer : public std::vector<std::vector<double>> {
public:
    ZBuffer(const int width, const int height);

};
namespace img {
    class EasyImage;
}



class Light {
public:
    Color ambientLight;
};
typedef std::list<Light> Lights3D;

class InfLight : public Light {
public:
    Vector3D ldVector; // richting van het licht
};

class PointLight : public Light {
public:
    Vector3D location;   // locatie van de lichtbron
    double spotAngle;    // optioneel voor spotlights
};



#endif //L2D_H
