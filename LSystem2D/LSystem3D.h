//
// Created by Hassane Balde on 19/05/2025.
//

#ifndef ENGINE_LSYSTEM3D_H
#define ENGINE_LSYSTEM3D_H
#include "../dataStructures.h"
#include "../gegevenClasses/ini_configuration.h"
#include "../gegevenClasses/l_parser.h"
#include "../gegevenClasses/vector3d.h"
#include "cmath"
#include "stack"
#include <iostream>

#include <string>
#include <fstream>
#include "../gegevenClasses/easy_image.h"
#include <limits>
#include "algorithm"

using namespace std;


class LSystem3D {
public:
    struct L3DPoint {
        Vector3D position;
        bool startNewLine;
    };

    static std::vector<L3DPoint> generatePoints(const LParser::LSystem3D &lsystem);

    // ➕ Voeg toe:
    static std::vector<Vector3D> extractPositions(const std::vector<L3DPoint> &l3dPoints);
    static Lines2D convertTo2DLines(const std::vector<L3DPoint> &points3D,
                                    const std::vector<Point2D> &points2D,
                                    const Color &lineColor);
};


#endif //ENGINE_LSYSTEM3D_H
