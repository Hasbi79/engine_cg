//
// Created by hassa on 11/04/2025.
//

#ifndef ZBUF_H
#define ZBUF_H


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

class Zbuf {

public:
    img::EasyImage drawZBufferedLines(const Lines2D &lines, const double size, Color background);
    bool isBackFace(const Vector3D &A, const Vector3D &B, const Vector3D &C);
    void draw_zbuf_triag(ZBuffer& buffer, img::EasyImage& image, Vector3D const& A, Vector3D const& B, Vector3D const& C,
        double d, double dx , double dy,Color color);

    img::EasyImage drawZBufferedTriangles(const Figures3D &figures, const double size, Color background);
};



#endif //ZBUF_H
