//
// Created by Hassane Balde on 25/04/2025.
//

#ifndef ENGINE_FRACTAAL_H
#define ENGINE_FRACTAAL_H
#include "../dataStructures.h"


class Fractaal {
public:
    Fractaal();
    void generateFractalBuckyBall(Figure& fig , Figures3D & fractaal , const int nr_iterations,const double scale);
    void createMengerSponge(Figure &fig, Figures3D &fractal, const int nr_iterations, const double scale);



};


#endif //ENGINE_FRACTAAL_H
