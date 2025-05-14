//
// Created by hassa on 11/04/2025.
//

#include "Zbuf.h"

img::EasyImage drawZBufferedLines(const Lines2D &lines, const double size, Color background) {
    // Handle empty line collection
    if (lines.empty()) {
        std::cerr << "Warning: No lines to draw, returning default 1x1 image" << std::endl;
        img::EasyImage image(1, 1);
        image(0, 0) = img::Color(
                background.red * 255,
                background.green * 255,
                background.blue * 255
        );
        return image;
    }

    // Find boundaries of lines for scaling
    double Xmax = std::numeric_limits<double>::lowest();
    double Xmin = std::numeric_limits<double>::max();
    double Ymax = std::numeric_limits<double>::lowest();
    double Ymin = std::numeric_limits<double>::max();

    for (const Line2D &line : lines) {
        Xmin = std::min({Xmin, line.p1.x, line.p2.x});
        Xmax = std::max({Xmax, line.p1.x, line.p2.x});
        Ymax = std::max({Ymax, line.p1.y, line.p2.y});
        Ymin = std::min({Ymin, line.p1.y, line.p2.y});
    }

    // Calculate ranges
    double xrange = Xmax - Xmin;
    double yrange = Ymax - Ymin;

    // Avoid division by zero and handle degenerate cases
    if (xrange <= 0 || yrange <= 0) {
        xrange = std::max(xrange, 1.0);
        yrange = std::max(yrange, 1.0);
    }

    // Calculate image dimensions
    int imageX = static_cast<int>(size * (xrange / std::max(xrange, yrange)));
    int imageY = static_cast<int>(size * (yrange / std::max(xrange, yrange)));

    // Ensure minimum image dimensions
    imageX = std::max(imageX, 1);
    imageY = std::max(imageY, 1);

    // Create and initialize image with background color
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

    // Initialize the ZBuffer with correct dimensions
    ZBuffer zBuffer(imageX, imageY);

    // Calculate scaling factors
    double d = 0.95 * (imageX / xrange);
    double DCx = (Xmin + Xmax) / 2 * d;
    double DCy = (Ymin + Ymax) / 2 * d;
    double dx = (imageX / 2) - DCx;
    double dy = (imageY / 2) - DCy;

    // Process each line
    for (const Line2D &line : lines) {
        int x1 = static_cast<int>(line.p1.x * d + dx);
        int y1 = static_cast<int>(line.p1.y * d + dy);
        int x2 = static_cast<int>(line.p2.x * d + dx);
        int y2 = static_cast<int>(line.p2.y * d + dy);

        // Clip coordinates to image boundaries
        x1 = std::min(std::max(x1, 0), imageX - 1);
        y1 = std::min(std::max(y1, 0), imageY - 1);
        x2 = std::min(std::max(x2, 0), imageX - 1);
        y2 = std::min(std::max(y2, 0), imageY - 1);

        // Convert color components to 0-255 range for EasyImage
        img::Color imgColor(
                static_cast<uint8_t>(line.color.red * 255),
                static_cast<uint8_t>(line.color.green * 255),
                static_cast<uint8_t>(line.color.blue * 255)
        );

        // Draw the Z-buffered line
        image.draw_zbuf_line(zBuffer, x1, y1, line.z1, x2, y2, line.z2, imgColor);
    }

    return image;
}


img::EasyImage drawZBufferedTriangles(Figures3D &figuren, const Lines2D &lines, const double size, Color background) {
    double xMin = std::numeric_limits<double>::max();
    double xMax = std::numeric_limits<double>::lowest();
    double yMin = std::numeric_limits<double>::max();
    double yMax = std::numeric_limits<double>::lowest();

    for (const Line2D &line : lines) {
        xMin = std::min(xMin, std::min(line.p1.x, line.p2.x));
        xMax = std::max(xMax, std::max(line.p1.x, line.p2.x));
        yMin = std::min(yMin, std::min(line.p1.y, line.p2.y));
        yMax = std::max(yMax, std::max(line.p1.y, line.p2.y));
    }

    double xRange = xMax - xMin;
    double yRange = yMax - yMin;
    double maxRange = std::max(xRange, yRange);

    int imageX = std::max(1, static_cast<int>(std::round(size * xRange / maxRange)));
    int imageY = std::max(1, static_cast<int>(std::round(size * yRange / maxRange)));

    img::EasyImage image(imageX, imageY);
    for (int y = 0; y < image.get_height(); ++y) {
        for (int x = 0; x < image.get_width(); ++x) {
            image(x, y) = img::Color(
                    background.red * 255,
                    background.green * 255,
                    background.blue * 255
            );
        }
    }

    ZBuffer zBuffer(imageX, imageY);

    double d = 0.95 * imageX / xRange;
    double dcx = d * (xMin + xMax) / 2.0;
    double dcy = d * (yMin + yMax) / 2.0;
    double dx = imageX / 2.0 - dcx;
    double dy = imageY / 2.0 - dcy;

    for (auto &figuur : figuren) {
        for (const auto &face : figuur.faces) {
            // Gebruik jouw triangulatiefunctie vanuit Lichamen
            Lichamen helper;
            std::vector<Face> driehoeken = helper.triangulatie(face);
            for (const auto &triFace : driehoeken) {
                Vector3D A = figuur.points[triFace.point_indexes[0]];
                Vector3D B = figuur.points[triFace.point_indexes[1]];
                Vector3D C = figuur.points[triFace.point_indexes[2]];

                image.draw_zbuf_triag(zBuffer, A, B, C, d, dx, dy, img::Color(
                        figuur.color.red * 255,
                        figuur.color.green * 255,
                        figuur.color.blue * 255));
            }
        }
    }

    return image;
}



img::EasyImage drawZBufferedLightedTriangles(Figures3D &figuren, const Lines2D &lines, const double &size,Color background, Lights3D &lights) {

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


    for (auto &fi : figuren) {
        for (auto &face : fi.faces) {
            Lichamen helper;
            std::vector<Face> driehoeken = helper.triangulatie(face);
            for (const auto &tri : driehoeken) {
                Vector3D A = fi.points[tri.point_indexes[0]];
                Vector3D B = fi.points[tri.point_indexes[1]];
                Vector3D C = fi.points[tri.point_indexes[2]];

                image.draw_zbuf_triag(
                        zBuffer, A, B, C, d, dx, dy,
                        img::Color(
                                fi.ambientReflection.red * 255,
                                fi.ambientReflection.green * 255,
                                fi.ambientReflection.blue * 255
                        ),
                        img::Color(
                                fi.diffuseReflection.red * 255,
                                fi.diffuseReflection.green * 255,
                                fi.diffuseReflection.blue * 255
                                ),
                        fi.reflectionCoefficient,
                        lights
                );
            }
        }
    }
    return image;
}