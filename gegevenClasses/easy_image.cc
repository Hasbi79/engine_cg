/*
 * easy_image.cc
 * Copyright (C) 2011  Daniel van den Akker
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#include "easy_image.h"
#include <algorithm>
#include <assert.h>
#include <math.h>
#include <iostream>
#include <sstream>

#ifndef le32toh
#define le32toh(x) (x)
#endif

namespace
{
	//structs borrowed from wikipedia's article on the BMP file format
	struct bmpfile_magic
	{
			uint8_t magic[2];
	};

	struct bmpfile_header
	{
			uint32_t file_size;
			uint16_t reserved_1;
			uint16_t reserved_2;
			uint32_t bmp_offset;
	};
	struct bmp_header
	{
			uint32_t header_size;
			int32_t width;
			int32_t height;
			uint16_t nplanes;
			uint16_t bits_per_pixel;
			uint32_t compress_type;
			uint32_t pixel_size;
			int32_t hres;
			int32_t vres;
			uint32_t ncolors;
			uint32_t nimpcolors;
	};
	//copy-pasted from lparser.cc to allow these classes to be used independently from each other
	class enable_exceptions
	{
		private:
			std::ios& ios;
			std::ios::iostate state;
		public:
			enable_exceptions(std::ios& an_ios, std::ios::iostate exceptions) :
				ios(an_ios)
			{
				state = ios.exceptions();
				ios.exceptions(exceptions);
			}
			~enable_exceptions()
			{
				ios.exceptions(state);
			}
	};
	//helper function to convert a number (char, int, ...) to little endian
	//regardless of the endiannes of the system
	//more efficient machine-dependent functions exist, but this one is more portable
	template<typename T> T to_little_endian(T value)
	{
		//yes, unions must be used with caution, but this is a case in which a union is needed
		union
		{
				T t;
				uint8_t bytes[sizeof(T)];
		} temp_storage;

		for (uint8_t i = 0; i < sizeof(T); i++)
		{
			temp_storage.bytes[i] = value & 0xFF;
			value >>= 8;
		}
		return temp_storage.t;
	}

	template<typename T> T from_little_endian(T value)
	{
		//yes, unions must be used with caution, but this is a case in which a union is needed
		union
		{
				T t;
				uint8_t bytes[sizeof(T)];
		} temp_storage;
		temp_storage.t = value;
		T retVal = 0;

		for (uint8_t i = 0; i < sizeof(T); i++)
		{
			retVal = (retVal << 8) | temp_storage.bytes[sizeof(T) - i - 1];
		}
		return retVal;
	}

}
img::Color::Color() :
	blue(0), green(0), red(0)
{
}
img::Color::Color(uint8_t r, uint8_t g, uint8_t b) :
	blue(b), green(g), red(r)
{
}
img::Color::~Color()
{
}

img::UnsupportedFileTypeException::UnsupportedFileTypeException(std::string const& msg) :
	message(msg)
{
}
img::UnsupportedFileTypeException::UnsupportedFileTypeException(const UnsupportedFileTypeException &original)
: std::exception(original)
, message(original.message)
{
}
img::UnsupportedFileTypeException::~UnsupportedFileTypeException() throw ()
{
}
img::UnsupportedFileTypeException& img::UnsupportedFileTypeException::operator=(UnsupportedFileTypeException const& original)
{
	this->message = original.message;
	return *this;
}
const char* img::UnsupportedFileTypeException::what() const throw ()
{
	return message.c_str();
}

img::EasyImage::EasyImage() :
	width(0), height(0), bitmap()
{
}

img::EasyImage::EasyImage(unsigned int _width, unsigned int _height, Color color) :
	width(_width), height(_height), bitmap(width * height, color)
{
}

img::EasyImage::EasyImage(EasyImage const& img) :
	width(img.width), height(img.height), bitmap(img.bitmap)
{
}

img::EasyImage::~EasyImage()
{
	bitmap.clear();
}

img::EasyImage& img::EasyImage::operator=(img::EasyImage const& img)
{
	width = img.width;
	height = img.height;
	bitmap.assign(img.bitmap.begin(),img.bitmap.end());
	return (*this);
}

unsigned int img::EasyImage::get_width() const
{
	return width;
}

unsigned int img::EasyImage::get_height() const
{
	return height;
}

void img::EasyImage::clear(Color color)
{
	for (std::vector<Color>::iterator i = bitmap.begin(); i != bitmap.end(); i++)
	{
		*i = color;
	}
}

img::Color& img::EasyImage::operator()(unsigned int x, unsigned int y)
{
	assert(x < this->width);
	assert(y < this->height);
	return bitmap.at(x * height + y);
}

img::Color const& img::EasyImage::operator()(unsigned int x, unsigned int y) const
{
	assert(x < this->width);
	assert(y < this->height);
	return bitmap.at(x * height + y);
}

void img::EasyImage::draw_line(unsigned int x0, unsigned int y0, unsigned int x1, unsigned int y1, Color color)
{
	if (x0 >= this->width || y0 >= this->height || x1 >= this->width || y1 > this->height) {
		std::stringstream ss;
		ss << "Drawing line from (" << x0 << "," << y0 << ") to (" << x1 << "," << y1 << ") in image of width "
			<< this->width << " and height " << this->height;
		throw std::runtime_error(ss.str());
	}
	if (x0 == x1)
	{
		// Special case for vertical line
		for (int i = (int) (std::max(y0, y1) - std::min(y0, y1)); i >= 0; i--)
		{
			(*this)(x0, std::min(y0, y1) + i) = color;
		}
	}
	else if (y0 == y1)
	{
		// Special case for horizontal line
		for (int i = (int) (std::max(x0, x1) - std::min(x0, x1)); i >= 0; i--)
		{
			(*this)(std::min(x0, x1) + i, y0) = color;
		}
	}
	else
	{
		if (x0 > x1)
		{
			// Flip points if x1 > x0 to ensure x0 has the lowest value
			std::swap(x0, x1);
			std::swap(y0, y1);
		}
		double m = ((double)y1 - (double)y0) / ((double)x1 - (double)x0);
		if (-1.0 <= m && m <= 1.0)
		{
			for (int i = (int) (x1 - x0); i >= 0; i--)
			{
				(*this)(x0 + i, (unsigned int)round(y0 + m * i)) = color;
			}
		}
		else if (m > 1.0)
		{
			for (int i = (int) (y1 - y0); i >= 0; i--)
			{
				(*this)((unsigned int)round(x0 + (i / m)), y0 + i) = color;
			}
		}
		else if (m < -1.0)
		{
			for (int i = (int) (y0 - y1); i >= 0; i--)
			{
				(*this)((unsigned int)round(x0 - (i / m)), y0 - i) = color;
			}
		}
	}
}

// gemaakt met ai
void img::EasyImage::draw_zbuf_line(ZBuffer &zBuffer,
                                   unsigned int x0,
                                   unsigned int y0,
                                   double z0,
                                   unsigned int x1,
                                   unsigned int y1,
                                   double z1,
                                   Color color) {
    // Bounds checking
    if (x0 >= this->width || y0 >= this->height || x1 >= this->width || y1 >= this->height) {
        std::stringstream ss;
        ss << "Drawing line from (" << x0 << "," << y0 << ") to (" << x1 << "," << y1 << ") in image of width "
           << this->width << " and height " << this->height;
        throw std::runtime_error(ss.str());
    }

    // Calculate inverse z values for better interpolation
    double inv_z0 = 1.0 / z0;
    double inv_z1 = 1.0 / z1;

    // Convert to signed ints for safer calculations
    int ix0 = static_cast<int>(x0);
    int iy0 = static_cast<int>(y0);
    int ix1 = static_cast<int>(x1);
    int iy1 = static_cast<int>(y1);

    // Calculate deltas
    int dx = std::abs(ix1 - ix0);
    int dy = std::abs(iy1 - iy0);

    // Determine step direction
    int sx = (ix0 < ix1) ? 1 : -1;
    int sy = (iy0 < iy1) ? 1 : -1;

    // Initial error term
    int err = dx - dy;

    // Use Bresenham's algorithm to ensure all pixels are drawn
    while (true) {
        // If we're within bounds
        if (ix0 >= 0 && ix0 < static_cast<int>(this->width) &&
            iy0 >= 0 && iy0 < static_cast<int>(this->height)) {

            // Calculate interpolation factor
            double p;
            if (dx > dy) {
                // Primarily horizontal line
                p = (dx == 0) ? 0.0 : std::abs(static_cast<double>(ix0 - x0) / static_cast<double>(ix1 - x0));
            } else {
                // Primarily vertical line
                p = (dy == 0) ? 0.0 : std::abs(static_cast<double>(iy0 - y0) / static_cast<double>(iy1 - y0));
            }

            // Handle possible NaN or inf
            if (std::isnan(p) || std::isinf(p)) {
                p = 0.0;
            }

            // Interpolate 1/z (handle the case where points were swapped)
            double inv_z;
            if ((ix0 == ix1 && iy0 == iy1) || (sx * sy < 0)) {
                // Points are the same or we're moving in opposite directions
                inv_z = (1.0 - p) * inv_z0 + p * inv_z1;
            } else {
                // Normal case
                inv_z = p * inv_z1 + (1.0 - p) * inv_z0;
            }

            // Z-buffer check
            if (inv_z > 1.0 / zBuffer[iy0][ix0]) {
                (*this)(ix0, iy0) = color;
                zBuffer[iy0][ix0] = 1.0 / inv_z;
            }
        }

        // Exit condition
        if (ix0 == ix1 && iy0 == iy1) {
            break;
        }

        // Update error term and coordinates
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            ix0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            iy0 += sy;
        }
    }
}


void img::EasyImage::draw_zbuf_triag(ZBuffer &zBuffer,
                                     const Vector3D &A,
                                     const Vector3D &B,
                                     const Vector3D &C,
                                     double d,
                                     double dx,
                                     double dy,
                                     Color color) {


    // 1) Project the 3D points to 2D screen coordinates
    Point2D projA{(d * A.x) / -A.z + dx, (d * A.y) / -A.z + dy};
    Point2D projB{(d * B.x) / -B.z + dx, (d * B.y) / -B.z + dy};
    Point2D projC{(d * C.x) / -C.z + dx, (d * C.y) / -C.z + dy};

    // Zorg dat ambientReflection correct geschaald is van [0,1] naar [0,255]
    // (indien nodig, afhankelijk van hoe deze functie wordt aangeroepen)

    // 2) Find the bounding box of the triangle
    // Calculate integer min/max y values with appropriate rounding
    int Ymin = std::floor(std::min({projA.y, projB.y, projC.y}) + 0.5);
    int Ymax = std::ceil(std::max({projA.y, projB.y, projC.y}) - 0.5);





    // Check if the triangle is degenerate (line or point)
    if (Ymin > Ymax) return;

    // 3) For each scanline
    for (int y = Ymin; y <= Ymax; ++y) {
        // Values to track intersection with each edge
        double xL_AB = std::numeric_limits<double>::infinity();
        double xL_AC = std::numeric_limits<double>::infinity();
        double xL_BC = std::numeric_limits<double>::infinity();
        double xR_AB = -std::numeric_limits<double>::infinity();
        double xR_AC = -std::numeric_limits<double>::infinity();
        double xR_BC = -std::numeric_limits<double>::infinity();

        // Check edge AB
        if ((y - projA.y) * (y - projB.y) <= 0 && projA.y != projB.y) {
            double t = (y - projB.y) / (projA.y - projB.y);
            double x = projB.x + t * (projA.x - projB.x);
            // in theorie xl(pq) en xr(pq) = xi
            xL_AB = x;
            xR_AB = x;
        }

        // Check edge AC
        if ((y - projA.y) * (y - projC.y) <= 0 && projA.y != projC.y) {
            double t = (y - projC.y) / (projA.y - projC.y);
            double x = projC.x + t * (projA.x - projC.x);
            xL_AC = x;
            xR_AC = x;
        }

        // Check edge BC
        if ((y - projB.y) * (y - projC.y) <= 0 && projB.y != projC.y) {
            double t = (y - projC.y) / (projB.y - projC.y);
            double x = projC.x + t * (projB.x - projC.x);
            xL_BC = x;
            xR_BC = x;
        }

        // Eerst afronden met std::round(), daarna casten naar int
        // Bereken de uiteindelijke xL en xR voor de scanlijn
        int xL = static_cast<int>(std::round(std::min({xL_AB, xL_AC, xL_BC}) + 0.5));
        int xR = static_cast<int>(std::round(std::max({xR_AB, xR_AC, xR_BC}) - 0.5));


        //G cordinaten berekenen
        double xG = (projA.x + projB.x + projC.x)/3.0;
        double yG = (projA.y + projB.y + projC.y)/3.0;

        //1/z waarde bij G berekenen
        double invZA = 1.0/A.z;
        double invZB = 1.0/B.z;
        double invZC = 1.0/C.z;
        double invZG = (invZA + invZB + invZC)/3.0;

        // Bereken de vectoren AB en AC
        Vector3D AB = B - A;
        Vector3D AC = C - A;

        // Bereken de normaalvector w door het kruisproduct van AB en AC
        Vector3D w;
        w.x = AB.y * AC.z - AB.z * AC.y;
        w.y = AB.z * AC.x - AB.x * AC.z;
        w.z = AB.x * AC.y - AB.y * AC.x;

        // Bereken de waarde van k
        double k = w.x * A.x + w.y * A.y + w.z * A.z;

        // Bereken dz/dx en dz/dy
        double dzdx = w.x / (-d * k);
        double dzdy = w.y / (-d * k);

        for (int x = xL; x <= xR; x++) {
            // Skip if outside image boundaries
            if (x < 0 || x >= width || y < 0 || y >= height) {
                continue;
            }

            // Calculate 1/z at pixel (x,y)
            double oneOverZ = 1.0001 * invZG + (x - xG) * dzdx + (y - yG) * dzdy;

            // Z-buffer check: if this pixel is closer (larger 1/z value)
            if (oneOverZ <  zBuffer[y][x]) {
                // Update Z-buffer and set pixel color
                zBuffer[y][x] = oneOverZ;
                // Zorg dat ambientReflection correct geschaald is van [0,1] naar [0,255] indien nodig
                (*this)(x, y) = Color(
                    static_cast<uint8_t>(std::round(color.red)),
                    static_cast<uint8_t>(std::round(color.green)),
                    static_cast<uint8_t>(std::round(color.blue))
                );
            }
        }

    }

}

void img::EasyImage::draw_zbuf_triag(ZBuffer &zBuffer, const Vector3D &A, const Vector3D &B, const Vector3D &C,
                                     double d, double dx, double dy, img::Color ambientReflection,
                                     img::Color diffuseReflection, double reflectionCoeff, Lights3D &lights) {


    // 1) Project the 3D points to 2D screen coordinates
    Point2D projA, projB, projC;
    projA.x = (d*A.x)/(-A.z) + dx;
    projA.y = (d*A.y)/(-A.z) + dy;

    projB.x = (d*B.x)/(-B.z) + dx;
    projB.y = (d*B.y)/(-B.z) + dy;

    projC.x = (d*C.x)/(-C.z) + dx;
    projC.y = (d*C.y)/(-C.z) + dy;

    //G cordinaten berekenen
    double xG = (projA.x + projB.x + projC.x)/3.0;
    double yG = (projA.y + projB.y + projC.y)/3.0;

    //1/z waarde bij G berekenen
    double invZA = 1.0/A.z;
    double invZB = 1.0/B.z;
    double invZC = 1.0/C.z;
    double invZG = (invZA + invZB + invZC)/3.0;

    //voor dit heb ik AI gebruikt want ik was niet zeker hoe ik dat ga moeten doen
    int minX = std::max(0, static_cast<int>(std::min({projA.x, projB.x, projC.x})));
    int maxX = std::min(static_cast<int>(get_width()) - 1, static_cast<int>(std::max({projA.x, projB.x, projC.x})));
    int minY = std::max(0, static_cast<int>(std::min({projA.y, projB.y, projC.y})));
    int maxY = std::min(static_cast<int>(get_height()) - 1, static_cast<int>(std::max({projA.y, projB.y, projC.y})));

    //calculatie van dzdx en dzdy:
    //eerst de vector berekenen van A naar B en van A naar C
    Vector3D AB = B - A;
    Vector3D AC = C - A;
    Vector3D w = Vector3D::cross(AB, AC);  // gebruikt jouw versie correct
    w.normalise();

    //de waarde van k berekenen
    double k = w.x*A.x + w.y*A.y + w.z*A.z;

    //dzdx en dzdy berekenen
    double dzdx = w.x/(-d * k);
    double dzdy = w.y/(-d * k);

    double redComponent = 0.0;
    double greenComponent = 0.0;
    double blueComponent = 0.0;

    w.normalise();
    Vector3D n = w;

    for (auto light: lights){
        redComponent += light.ambientLight.red*ambientReflection.red;
        greenComponent += light.ambientLight.green*ambientReflection.green;
        blueComponent += light.ambientLight.blue*ambientReflection.blue;

        if (light.ldDirectionLight){
            Vector3D l;
            l.x = -light.ldVector.x * d;
            l.y = -light.ldVector.y * d;
            l.z = -light.ldVector.z * d;
            l.normalise();
            double cosa = l.dot(n);

            if (cosa > 0) {
                redComponent   += (light.diffuseLight.red   * diffuseReflection.red)   * cosa;
                greenComponent += (light.diffuseLight.green * diffuseReflection.green) * cosa;
                blueComponent  += (light.diffuseLight.blue  * diffuseReflection.blue)  * cosa;
            }
        }

        if (light.ldPuntlicht){
            Vector3D G = (A + B + C) / 3.0;
            Vector3D l = light.location - G;
            l.normalise();

            double cosa = l.dot(n);

            if (cosa > 0) {
                redComponent   += (light.diffuseLight.red   * diffuseReflection.red)   * cosa;
                greenComponent += (light.diffuseLight.green * diffuseReflection.green) * cosa;
                blueComponent  += (light.diffuseLight.blue  * diffuseReflection.blue)  * cosa;
            }

        }
    }

    redComponent   = std::min(redComponent, 255.0);
    greenComponent = std::min(greenComponent, 255.0);
    blueComponent  = std::min(blueComponent, 255.0);
    Color finalColor = img::Color(redComponent,greenComponent,blueComponent);

    //in dit stukje ben ik problemen tegen gekomen en ik moest AI vragen voor een oplossing of een betere aproach
    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {

            //De Ai heeft me dit manier gegeven om de berekening te maken. het resultaten hierval waren geldig dus ik heb het op dit gehouden. (is dit plagiaat?)
            //kijken of (x,y) coridnaat binnen de driehoek ligt
            double area = 0.5 * ((projB.x - projA.x) * (projC.y - projA.y) - (projB.y - projA.y) * (projC.x - projA.x));
            double a = 0.5 * ((projB.x - x) * (projC.y - y) - (projB.y - y) * (projC.x - x)) / area;
            double b = 0.5 * ((projC.x - x) * (projA.y - y) - (projC.y - y) * (projA.x - x)) / area;
            double c = 1.0 - a - b;

            //als de punt binnen de driehoek zit
            if (a >= 0 && b >= 0 && c >= 0) {
                //1/z berkenen
                double invZ = 1.0001 * invZG + (x - xG) * dzdx + (y - yG) * dzdy;

                //kijken of het gekleurd moet worden of niet volgens de zbuffer.
                if (invZ < zBuffer[y][x]) {
                    zBuffer[y][x] = invZ;
                    (*this)(x, y) = finalColor;
                }
            }
        }
    }
}





std::ostream& img::operator<<(std::ostream& out, EasyImage const& image)
{

	//temporaryily enable exceptions on output stream
	enable_exceptions(out, std::ios::badbit | std::ios::failbit);
	//declare some struct-vars we're going to need:
	bmpfile_magic magic;
	bmpfile_header file_header;
	bmp_header header;
	uint8_t padding[] =
	{ 0, 0, 0, 0 };
	//calculate the total size of the pixel data
	unsigned int line_width = image.get_width() * 3; //3 bytes per pixel
	unsigned int line_padding = 0;
	if (line_width % 4 != 0)
	{
		line_padding = 4 - (line_width % 4);
	}
	//lines must be aligned to a multiple of 4 bytes
	line_width += line_padding;
	unsigned int pixel_size = image.get_height() * line_width;

	//start filling the headers
	magic.magic[0] = 'B';
	magic.magic[1] = 'M';

	file_header.file_size = to_little_endian(pixel_size + sizeof(file_header) + sizeof(header) + sizeof(magic));
	file_header.bmp_offset = to_little_endian(sizeof(file_header) + sizeof(header) + sizeof(magic));
	file_header.reserved_1 = 0;
	file_header.reserved_2 = 0;
	header.header_size = to_little_endian(sizeof(header));
	header.width = to_little_endian(image.get_width());
	header.height = to_little_endian(image.get_height());
	header.nplanes = to_little_endian(1);
	header.bits_per_pixel = to_little_endian(24);//3bytes or 24 bits per pixel
	header.compress_type = 0; //no compression
	header.pixel_size = pixel_size;
	header.hres = to_little_endian(11811); //11811 pixels/meter or 300dpi
	header.vres = to_little_endian(11811); //11811 pixels/meter or 300dpi
	header.ncolors = 0; //no color palette
	header.nimpcolors = 0;//no important colors

	//okay that should be all the header stuff: let's write it to the stream
	out.write((char*) &magic, sizeof(magic));
	out.write((char*) &file_header, sizeof(file_header));
	out.write((char*) &header, sizeof(header));

	//okay let's write the pixels themselves:
	//they are arranged left->right, bottom->top, b,g,r
	for (unsigned int i = 0; i < image.get_height(); i++)
	{
		//loop over all lines
		for (unsigned int j = 0; j < image.get_width(); j++)
		{
			//loop over all pixels in a line
			//we cast &color to char*. since the color fields are ordered blue,green,red they should be written automatically
			//in the right order
			out.write((char*) &image(j, i), 3 * sizeof(uint8_t));
		}
		if (line_padding > 0)
			out.write((char*) padding, line_padding);
	}
	//okay we should be done
	return out;
}
std::istream& img::operator>>(std::istream& in, EasyImage & image)
{
	enable_exceptions(in, std::ios::badbit | std::ios::failbit);
	//declare some struct-vars we're going to need
	bmpfile_magic magic;
	bmpfile_header file_header;
	bmp_header header;
	//a temp buffer for reading the padding at the end of each line
	uint8_t padding[] =
	{ 0, 0, 0, 0 };

	//read the headers && do some sanity checks
	in.read((char*) &magic, sizeof(magic));
	if (magic.magic[0] != 'B' || magic.magic[1] != 'M')
		throw UnsupportedFileTypeException("Could not parse BMP File: invalid magic header");
	in.read((char*) &file_header, sizeof(file_header));
	in.read((char*) &header, sizeof(header));
	if (le32toh(header.pixel_size) + le32toh(file_header.bmp_offset) != le32toh(file_header.file_size))
		throw UnsupportedFileTypeException("Could not parse BMP File: file size mismatch");
	if (le32toh(header.header_size) != sizeof(header))
		throw UnsupportedFileTypeException("Could not parse BMP File: Unsupported BITMAPV5HEADER size");
	if (le32toh(header.compress_type) != 0)
		throw UnsupportedFileTypeException("Could not parse BMP File: Only uncompressed BMP files can be parsed");
	if (le32toh(header.nplanes) != 1)
		throw UnsupportedFileTypeException("Could not parse BMP File: Only one plane should exist in the BMP file");
	if (le32toh(header.bits_per_pixel) != 24)
		throw UnsupportedFileTypeException("Could not parse BMP File: Only 24bit/pixel BMP's are supported");
	//if height<0 -> read top to bottom instead of bottom to top
	bool invertedLines = from_little_endian(header.height) < 0;
	image.height = std::abs(from_little_endian(header.height));
	image.width = std::abs(from_little_endian(header.width));
	unsigned int line_padding = from_little_endian(header.pixel_size) / image.height - (3 * image.width);
	//re-initialize the image bitmap
	image.bitmap.clear();
	image.bitmap.assign(image.height * image.width, Color());
	//okay let's read the pixels themselves:
	//they are arranged left->right., bottom->top if height>0, top->bottom if height<0, b,g,r
	for (unsigned int i = 0; i < image.get_height(); i++)
	{
		//loop over all lines
		for (unsigned int j = 0; j < image.get_width(); j++)
		{
			//loop over all pixels in a line
			//we cast &color to char*. since the color fields are ordered blue,green,red, the data read should be written in the right variables
			if (invertedLines)
			{
				//store top-to-bottom
				in.read((char*) &image(j, image.height - 1 - i), 3 * sizeof(uint8_t));
			}
			else
			{
				//store bottom-to-top
				in.read((char*) &image(j, i), 3 * sizeof(uint8_t));
			}
		}
		if (line_padding > 0)
		{
			in.read((char*) padding, line_padding);
		}
	}
	//okay we're done
	return in;
}
