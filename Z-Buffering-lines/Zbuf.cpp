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


void Zbuf::draw_zbuf_triag(ZBuffer &zBuffer, img::EasyImage &image, Vector3D const& A, Vector3D const& B, Vector3D const& C, double d, double dx, double dy, Color color) {
    // Project 3D points to 2D
    Point2D projA, projB, projC;
    projA.x = (d*A.x)/(-A.z) + dx;
    projA.y = (d*A.y)/(-A.z) + dy;
    projB.x = (d*B.x)/(-B.z) + dx;
    projB.y = (d*B.y)/(-B.z) + dy;
    projC.x = (d*C.x)/(-C.z) + dx;
    projC.y = (d*C.y)/(-C.z) + dy;

    // Calculate centroid coordinates
    double xG = (projA.x + projB.x + projC.x)/3.0;
    double yG = (projA.y + projB.y + projC.y)/3.0;

    // Calculate 1/z values
    double invZA = 1.0/(-A.z);
    double invZB = 1.0/(-B.z);
    double invZC = 1.0/(-C.z);
    double invZG = (invZA + invZB + invZC)/3.0;

    // Find bounding box with bounds checking
    int minX = std::max(0, static_cast<int>(std::min({projA.x, projB.x, projC.x})));
    int maxX = std::min(static_cast<int>(image.get_width()) - 1, static_cast<int>(std::max({projA.x, projB.x, projC.x})));
    int minY = std::max(0, static_cast<int>(std::min({projA.y, projB.y, projC.y})));
    int maxY = std::min(static_cast<int>(image.get_height()) - 1, static_cast<int>(std::max({projA.y, projB.y, projC.y})));

    // Calculate vectors from A to B and A to C
    Vector3D AB = B-A;
    Vector3D AC = C-A;

    // Calculate normal vector using cross product
    Vector3D w;
    w.x = AB.y*AC.z - AB.z*AC.y;
    w.y = AB.z*AC.x - AB.x*AC.z;
    w.z = AB.x*AC.y - AB.y*AC.x;

    // Calculate plane equation constant k
    double k = w.x*A.x + w.y*A.y + w.z*A.z;

    // Calculate dzdx and dzdy
    double dzdx = w.x/(-d * k);
    double dzdy = w.y/(-d * k);

    // Convert color for image
    img::Color imgColor(color.red * 255, color.green * 255, color.blue * 255);

    // Loop through bounding box
    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            // Calculate barycentric coordinates
            double area = 0.5 * ((projB.x - projA.x) * (projC.y - projA.y) - (projB.y - projA.y) * (projC.x - projA.x));
            double a = 0.5 * ((projB.x - x) * (projC.y - y) - (projB.y - y) * (projC.x - x)) / area;
            double b = 0.5 * ((projC.x - x) * (projA.y - y) - (projC.y - y) * (projA.x - x)) / area;
            double c = 1.0 - a - b;

            // Check if point is inside triangle
            if (a >= 0 && b >= 0 && c >= 0) {
                // Calculate 1/z at this point
                double invZ = 1.0001 * (invZG + (x - xG) * dzdx + (y - yG) * dzdy);

                // Z-buffer check
                if (invZ < zBuffer[y][x]) {
                    zBuffer[y][x] = invZ;
                    image(x, y) = imgColor;
                }
            }
        }
    }
}

img::EasyImage drawZBufferedTriangles(const Figures3D &figures, const double size, Color background) {
    // Handle empty figures
    if (figures.empty()) {
        std::cerr << "Warning: No figures to draw, returning default 1x1 image" << std::endl;
        img::EasyImage image(1, 1);
        image(0, 0) = img::Color(
                background.red * 255,
                background.green * 255,
                background.blue * 255
        );
        return image;
    }

    // Find boundaries of figures for scaling
    double Xmax = std::numeric_limits<double>::lowest();
    double Xmin = std::numeric_limits<double>::max();
    double Ymax = std::numeric_limits<double>::lowest();
    double Ymin = std::numeric_limits<double>::max();

    for (const Figure &figure : figures) {
        for (const Vector3D &point : figure.points) {
            // Calculate projection of point
            double x = point.x / -point.z;
            double y = point.y / -point.z;

            Xmin = std::min(Xmin, x);
            Xmax = std::max(Xmax, x);
            Ymax = std::max(Ymax, y);
            Ymin = std::min(Ymin, y);
        }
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

    // Create a Zbuf instance to access the draw_zbuf_triag method
    Zbuf zbuffer;

    // Process each figure
    for (const Figure &figure : figures) {
        for (const Face &face : figure.faces) {
            // Skip faces with less than 3 points
            if (face.point_indexes.size() < 3) continue;

            // Triangulate the face if it has more than 3 points
            std::vector<Face> triangles;
            if (face.point_indexes.size() == 3) {
                triangles.push_back(face);
            } else {
                // Triangulate by creating triangles from the first point to each subsequent pair
                for (size_t i = 1; i < face.point_indexes.size() - 1; i++) {
                    Face triangle;
                    triangle.point_indexes.push_back(face.point_indexes[0]);
                    triangle.point_indexes.push_back(face.point_indexes[i]);
                    triangle.point_indexes.push_back(face.point_indexes[i + 1]);
                    triangles.push_back(triangle);
                }
            }

            // Draw each triangle
            for (const Face &triangle : triangles) {
                // Get the three points of the triangle
                const Vector3D &A = figure.points[triangle.point_indexes[0]];
                const Vector3D &B = figure.points[triangle.point_indexes[1]];
                const Vector3D &C = figure.points[triangle.point_indexes[2]];

                // Draw the triangle with Z-buffering
                zbuffer.draw_zbuf_triag(zBuffer, image, A, B, C, d, dx, dy, figure.color);
            }
        }
    }

    return image;
}