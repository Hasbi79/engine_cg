//
// Created by Hassane Balde on 19/05/2025.
//

#include "LSystem3D.h"


std::vector<LSystem3D::L3DPoint> LSystem3D::generatePoints(const LParser::LSystem3D &lsystem) {
    std::vector<L3DPoint> points3D;

    // Hoek omzetten naar radialen
    const double PI = 3.14159265358979323846;
    const double angleRad = lsystem.get_angle() * PI / 180.0;

    // Inlezen initiator en aantal iteraties
    std::string currentString = lsystem.get_initiator();
    const int iterations = lsystem.get_nr_iterations();

    // Iteratief toepassen van de vervangingsregels
    for (int i = 0; i < iterations; i++) {
        std::string nextString;
        for (char symbol : currentString) {
            if (lsystem.get_alphabet().find(symbol) != lsystem.get_alphabet().end()) {
                nextString += lsystem.get_replacement(symbol);
            } else {
                nextString += symbol;
            }
        }
        currentString = nextString;
    }

    // Startpositie en -oriëntatie
    Vector3D position = Vector3D::point(0, 0, 0);
    Vector3D H = Vector3D::vector(1, 0, 0);  // Heading
    Vector3D L = Vector3D::vector(0, 1, 0);  // Left
    Vector3D U = Vector3D::vector(0, 0, 1);  // Up

    points3D.push_back({position, false});

    // Stacks voor haakjes-logica
    std::stack<Vector3D> positionStack;
    std::stack<Vector3D> HStack, LStack, UStack;

    // Interpretatie van de string met turtle-graphics
    for (char c : currentString) {
        if (c == '+') {
            Vector3D newH = H * cos(angleRad) + L * sin(angleRad);
            Vector3D newL = -H * sin(angleRad) + L * cos(angleRad);
            H = newH;
            L = newL;
        } else if (c == '-') {
            Vector3D newH = H * cos(-angleRad) + L * sin(-angleRad);
            Vector3D newL = -H * sin(-angleRad) + L * cos(-angleRad);
            H = newH;
            L = newL;
        } else if (c == '^') {
            Vector3D newH = H * cos(angleRad) + U * sin(angleRad);
            Vector3D newU = -H * sin(angleRad) + U * cos(angleRad);
            H = newH;
            U = newU;
        } else if (c == '&') {
            Vector3D newH = H * cos(-angleRad) + U * sin(-angleRad);
            Vector3D newU = -H * sin(-angleRad) + U * cos(-angleRad);
            H = newH;
            U = newU;
        } else if (c == '\\') {
            Vector3D newL = L * cos(angleRad) - U * sin(angleRad);
            Vector3D newU = L * sin(angleRad) + U * cos(angleRad);
            L = newL;
            U = newU;
        } else if (c == '/') {
            Vector3D newL = L * cos(-angleRad) - U * sin(-angleRad);
            Vector3D newU = L * sin(-angleRad) + U * cos(-angleRad);
            L = newL;
            U = newU;
        } else if (c == '|') {
            H = -H;
            L = -L;
        } else if (c == '(') {
            positionStack.push(position);
            HStack.push(H);
            LStack.push(L);
            UStack.push(U);
        } else if (c == ')') {
            position = positionStack.top(); positionStack.pop();
            H = HStack.top(); HStack.pop();
            L = LStack.top(); LStack.pop();
            U = UStack.top(); UStack.pop();
            points3D.push_back({position, true});
        } else {
            if (lsystem.draw(c)) {
                position = position + H;
                points3D.push_back({position, false});
            }
        }
    }

    return points3D;
}




std::vector<Vector3D> LSystem3D::extractPositions(const std::vector<L3DPoint> &l3dPoints) {
    std::vector<Vector3D> positions;
    positions.reserve(l3dPoints.size());

    for (const auto &point : l3dPoints) {
        positions.push_back(point.position);
    }

    return positions;
}

Lines2D LSystem3D::convertTo2DLines(const std::vector<L3DPoint> &points3D,
                                    const std::vector<Point2D> &points2D,
                                    const Color &lineColor) {
    Lines2D lines;

    for (size_t i = 1; i < points2D.size(); ++i) {
        if (points3D[i].startNewLine) continue;

        Line2D line;
        line.p1 = points2D[i - 1];
        line.p2 = points2D[i];

        line.z1 = points3D[i - 1].position.z;
        line.z2 = points3D[i].position.z;

        line.color = lineColor;
        lines.push_back(line);
    }

    return lines;
}
