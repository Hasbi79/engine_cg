//
// Created by hassa on 21/03/2025.
//

#ifndef L2D_H
#define L2D_H


#include "vector"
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

    std::vector<std::pair<int, int>> lines;
    std::vector<Vector3D> points;
    std::vector<Face> faces;
    Color color;
    Color ambientReflection;
    Color diffuseReflection;
    double reflectionCoefficient = 0.0;

    bool FigureGenerated = false;

    Matrix scalefigure(const double scale);
    void MengerSpongeHelper();

    Matrix rotateX(const double angle);
    Matrix rotateY(const double angle);
    Matrix rotateZ(const double angle);

    void trianguleer();

    Matrix translatie_matrix( const Vector3D & vector);

    void applyTransformation(const Matrix &m);
    void applyTransformationToFigures(Figure &figures, const Matrix &m);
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


class Light{
public:
    //de ambiente licht component
    Color ambientLight;
    Color diffuseLight;
    bool infinity = false;
    //de richting waarin het
    //licht schijnt
    bool ldDirectionLight = false;
    Vector3D ldVector;

    //de locatie van de puntbron
    bool ldPuntlicht = false;
    Vector3D location;
    //de hoek van een spotlicht
    double spotAngle;
};

typedef std::list<Light> Lights3D;

#endif //L2D_H
