//
// Created by Hassane Balde on 25/04/2025.
//

#include "Fractaal.h"

// figure fig is oorsporngelijke fig
// figure3d is output figure gefractaliseerde figuur

Fractaal::Fractaal() {}



void Fractaal::createMengerSponge(Figure &fig, Figures3D &fractal, const int nr_iterations, const double scale) {
    fig.MengerSpongeHelper(); // genereer basisgeometrie in fig
    Matrix scaleM = fig.scalefigure(1.0 / scale);

    fractal.push_back(fig);

    for (int i = 0; i < nr_iterations; i++) {
        Figures3D newFigures;
        for (auto currentFig: fractal) {
            for (int j = 0; j < 20; j++) {

                Figure newFig;
                newFig.points = currentFig.points;
                newFig.faces = currentFig.faces;
                newFig.color = currentFig.color;
                newFig.ambientReflection = currentFig.ambientReflection;

                newFig.applyTransformationToFigures(newFig, scaleM);

                Vector3D vector = currentFig.points[j] - newFig.points[j];
                Matrix translatieMatrix = currentFig.translatie_matrix(vector);

                newFig.applyTransformation(translatieMatrix);

                newFigures.push_back(newFig);

            }
        }
        fractal = newFigures;
    }
}



void Fractaal::generateFractalBuckyBall(Figure &fig, Figures3D &fractaal, const int nr_iterations, const double scale) {

    Figures3D huidigeLaag;
    huidigeLaag.push_back(fig);  // begin met het originele figuur

    for (int i = 0; i < nr_iterations; i++) {
        Figures3D volgendeLaag;  // hierin komen de nieuwe kleinere figuren

        for (Figure &basisFiguur : huidigeLaag) {
            for (size_t j = 0; j < basisFiguur.points.size(); ++j) {

                Figure newfigure = basisFiguur;

                // Schaalmatrix maken op basis van basisFiguur
                Matrix scaleMatrix = basisFiguur.scalefigure(1.0 / scale);
                newfigure.applyTransformation(scaleMatrix);

                Vector3D Pi = basisFiguur.points[j];        // origineel hoekpunt
                Vector3D Pi_prime = newfigure.points[j];    // geschaald hoekpunt

                Vector3D translatie = Pi - Pi_prime;        // verschuivingsvector
                Matrix translatieMatrix = basisFiguur.translatie_matrix(translatie);
                newfigure.applyTransformation(translatieMatrix);

                volgendeLaag.push_back(newfigure);
            }
        }

        huidigeLaag = volgendeLaag;
    }
    fractaal = huidigeLaag;
}
