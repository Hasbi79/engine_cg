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

    img::EasyImage drawZBufferedLines(const Lines2D &lines, const double size, Color background);

};



#endif //ZBUF_H
