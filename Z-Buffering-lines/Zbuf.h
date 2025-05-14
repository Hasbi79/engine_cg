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
#include "../3D-Lichamen/Lichamen.h"

class Zbuf {

public:
    img::EasyImage drawZBufferedLines(const Lines2D &lines, const double size, Color background);
    bool isBackFace(const Vector3D &A, const Vector3D &B, const Vector3D &C);
    img::EasyImage drawZBufferedTriangles(Figures3D &figuren, const Lines2D &lines, const double size, Color background, Lights3D &lights);
    img::EasyImage drawZBufferedLightedTriangles(Figures3D &figuren, const Lines2D &lines, const double &size,Color background, Lights3D &lights);


    };



#endif //ZBUF_H
