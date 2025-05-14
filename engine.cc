#include "gegevenClasses/easy_image.h"
#include "gegevenClasses/ini_configuration.h"

#include <fstream>
#include <iostream>


#include "dataStructures.h"
#include "algorithm"

#include <string>
#include "3D-lijntekening/Projection.h"

#include "3D-Lichamen/Lichamen.h"
#include "ComparingPics/ImageComparator.h"


using namespace std;



//declaratie van de methodes
img::EasyImage draw2DLines(const Lines2D &lines, int size, const Color &backgroundColor);
Lines2D generate2DLines(const ini::Configuration &configuration);
Figures3D generate3DFigures(const ini::Configuration & configuration);
img::EasyImage drawZBufferedLines(const Lines2D &lines, const double size, Color background);
img::EasyImage drawZBufferedTriangles(Figures3D &figuren, const Lines2D &lines, const double size, Color background);
img::EasyImage drawZBufferedLightedTriangles(Figures3D &figuren, const Lines2D &lines, const double &size,Color background, Lights3D &lights);


img::EasyImage generate_image(const ini::Configuration &configuration)
{
    int size = configuration ["General"]["size"];
    ini::DoubleTuple bg = configuration ["General"]["backgroundcolor"];
    std::string type = configuration["General"]["type"];

    Color backgroundColor;
    backgroundColor.red = bg[0];
    backgroundColor.green = bg[1];
    backgroundColor.blue = bg[2];

    if (type == "2DLSystem") {
        ini::DoubleTuple lc = configuration["2DLSystem"]["color"];
        Lines2D lines = generate2DLines(configuration);
        return draw2DLines(lines, size, backgroundColor);
    }
    else if (type == "Wireframe") {
        // Combineer 3D Lichamen + Lijntekeningen
        Figures3D figures;

        // Voeg lichamen toe indien het type bekend is
        Figures3D lichaamsfiguren = Lichamen().generate3DLichamen(configuration);
        figures.insert(figures.end(), lichaamsfiguren.begin(), lichaamsfiguren.end());

        // Voeg lijntekeningen toe indien figuren zonder type voorkomen
        Figures3D lijntekeningen = generate3DFigures(configuration);
        figures.insert(figures.end(), lijntekeningen.begin(), lijntekeningen.end());

        Lines2D lines = doProjection(figures);
        return draw2DLines(lines, size, backgroundColor);

    }
    if (type == "ZBufferedWireframe") {
        Figures3D figures;

        Figures3D lichaamsfiguren = Lichamen().generate3DLichamen(configuration);
        figures.insert(figures.end(), lichaamsfiguren.begin(), lichaamsfiguren.end());

        Figures3D lijntekeningen = generate3DFigures(configuration);
        figures.insert(figures.end(), lijntekeningen.begin(), lijntekeningen.end());

        Lines2D lines = doProjection(figures);

        return drawZBufferedLines(lines, size, backgroundColor);
    }
    if (type == "ZBuffering") {
        Figures3D figures;

        Figures3D lichaamsfiguren = Lichamen().generate3DLichamen(configuration);
        figures.insert(figures.end(), lichaamsfiguren.begin(), lichaamsfiguren.end());

        Figures3D lijntekeningen = generate3DFigures(configuration);
        figures.insert(figures.end(), lijntekeningen.begin(), lijntekeningen.end());

        Lines2D lines = doProjection(figures);
        return drawZBufferedTriangles(figures, lines, size, backgroundColor);
    }
    if (type == "Wireframe" || type == "ZBufferedWireframe" || type == "ZBuffering") {
        Figures3D figures;

        // This will now handle both regular and fractal figures
        Figures3D lichaamsfiguren = Lichamen().generate3DLichamen(configuration);
        figures.insert(figures.end(), lichaamsfiguren.begin(), lichaamsfiguren.end());

    }
    Lights3D lights;

    int nrLights = configuration["General"]["nrLights"];
    for (int i = 0; i < nrLights; ++i) {
        std::string lightName = "Light" + std::to_string(i);
        ini::DoubleTuple amb = configuration[lightName]["ambientLight"];
        Color ambient;
        ambient.red = amb[0];
        ambient.green = amb[1];
        ambient.blue = amb[2];

        Light light;
        light.ambientLight = ambient;
        lights.push_back(light);
    }
    if(type == "LightedZBuffering"){
        Figures3D  figures;

        Figures3D lichaamsfiguren = Lichamen().generate3DLichamen(configuration);
        figures.insert(figures.end(), lichaamsfiguren.begin(), lichaamsfiguren.end());


        Figures3D lijntekeningen = generate3DFigures(configuration);
        figures.insert(figures.end(), lijntekeningen.begin(), lijntekeningen.end());

        Lines2D lines = doProjection(figures);
        return drawZBufferedLightedTriangles(figures, lines, size, backgroundColor, lights);
    }


    return img::EasyImage(1,1);
}




int main(int argc, char const* argv[])
{
    int retVal = 0;
    try
    {
        std::vector<std::string> args = std::vector<std::string>(argv+1, argv+argc);
        if (args.empty()) {
            std::ifstream fileIn("filelist");
            std::string filelistName;
            while (std::getline(fileIn, filelistName)) {
                args.push_back(filelistName);
            }
        }
        for(std::string fileName : args)
        {
            ini::Configuration conf;
            try
            {
                std::ifstream fin(fileName);
                if (fin.peek() == std::istream::traits_type::eof()) {
                    std::cout << "Ini file appears empty. Does '" <<
                              fileName << "' exist?" << std::endl;
                    continue;
                }
                fin >> conf;
                fin.close();
            }
            catch(ini::ParseException& ex)
            {
                std::cerr << "Error parsing file: " << fileName << ": " << ex.what() << std::endl;
                retVal = 1;
                continue;
            }

            img::EasyImage image = generate_image(conf);
            if(image.get_height() > 0 && image.get_width() > 0)
            {
                std::string::size_type pos = fileName.rfind('.');
                if(pos == std::string::npos)
                {
                    //filename does not contain a '.' --> append a '.bmp' suffix
                    fileName += ".bmp";
                }
                else
                {
                    fileName = fileName.substr(0,pos) + ".bmp";
                }
                try
                {
                    std::ofstream f_out(fileName.c_str(),std::ios::trunc | std::ios::out | std::ios::binary);
                    f_out << image;

                }
                catch(std::exception& ex)
                {
                    std::cerr << "Failed to write image to file: " << ex.what() << std::endl;
                    retVal = 1;
                }
            }
            else
            {
                std::cout << "Could not generate image for " << fileName << std::endl;
            }
        }
    }
    catch(const std::bad_alloc &exception)
    {
        //When you run out of memory this exception is thrown. When this happens the return value of the program MUST be '100'.
        //Basically this return value tells our automated test scripts to run your engine on a pc with more memory.
        //(Unless of course you are already consuming the maximum allowed amount of memory)
        //If your engine does NOT adhere to this requirement you risk losing points because then our scripts will
        //mark the test as failed while in reality it just needed a bit more memory
        std::cerr << "Error: insufficient memory" << std::endl;
        retVal = 100;
    }
    ImageComparator image_comparator("./");
    image_comparator.compare();
    return retVal;
}