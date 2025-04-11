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