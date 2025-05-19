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
img::EasyImage L3Dsystemen(const ini::Configuration &configuration, bool Z = false) {
    // Stap 1: Configuratie lezen
    std::string inputfile = configuration["Figure0"]["inputfile"].as_string_or_die();
    std::vector<double> backColor = configuration["General"]["backgroundcolor"].as_double_tuple_or_die();
    std::vector<double> lineColor = configuration["Figure0"]["color"].as_double_tuple_or_die();
    int size = configuration["General"]["size"].as_int_or_die();
    std::vector<double> eyeValues = configuration["General"]["eye"].as_double_tuple_or_die();
    Vector3D eye = Vector3D::point(eyeValues[0], eyeValues[1], eyeValues[2]);

    Color background = {backColor[0], backColor[1], backColor[2]};
    Color line = {lineColor[0], lineColor[1], lineColor[2]};

    double scale = configuration["Figure0"]["scale"].as_double_or_die();
    double rotateX = configuration["Figure0"]["rotateX"].as_double_or_die();
    double rotateY = configuration["Figure0"]["rotateY"].as_double_or_die();
    double rotateZ = configuration["Figure0"]["rotateZ"].as_double_or_die();
    std::vector<double> centerValues = configuration["Figure0"]["center"].as_double_tuple_or_die();
    Vector3D center = Vector3D::point(centerValues[0], centerValues[1], centerValues[2]);

    // Stap 2: L-system inlezen
    LParser::LSystem3D lsystem;
    std::ifstream input_stream(inputfile);
    if (!input_stream.is_open()) throw std::runtime_error("Kon L3D-bestand niet openen");
    input_stream >> lsystem;

    // Stap 3: Turtle-punten genereren en omzetten
    std::vector<LSystem3D::L3DPoint> turtlePoints = LSystem3D::generatePoints(lsystem);
    std::vector<Vector3D> points3D = LSystem3D::extractPositions(turtlePoints);

    Figure fig;
    fig.points = points3D;
    fig.color = line;

    Matrix eyeMatrix = fig.eyePointTrans(eye);
    Matrix transform = fig.computeMatrix(scale, rotateX, rotateY, rotateZ, center, eyeMatrix);
    fig.applyTransformation(transform);

    // Stap 4: Projectie naar 2D
    std::vector<Point2D> projected;
    for (const auto &p : fig.points)
        projected.push_back(doProjection(p, 1));

    // Stap 5: Lijnen bouwen (met startNewLine logica)
    Lines2D lines = LSystem3D::convertTo2DLines(turtlePoints, projected, line);

    // Stap 6: Teken en return
    if (!Z)
        return draw2DLines(lines, size, background);
    else
        return drawZBufferedLines(lines, size, background);
}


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
        Figures3D figures;

        int nrFigures = configuration["General"]["nrFigures"].as_int_or_die();

        for (int i = 0; i < nrFigures; ++i) {
            std::string figName = "Figure" + std::to_string(i);
            std::string figType = configuration[figName]["type"].as_string_or_die();

            if (figType == "3DLSystem") {
                return L3Dsystemen(configuration, false);  // eventueel true voor Z-buffer
            }
        }

        // Geen 3DLSystem → gewoon verder
        Figures3D lichaamsfiguren = Lichamen().generate3DLichamen(configuration);
        Figures3D lijntekeningen = generate3DFigures(configuration);
        figures.insert(figures.end(), lichaamsfiguren.begin(), lichaamsfiguren.end());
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

    if (configuration["General"]["nrLights"].exists()) {
        int nrLights = configuration["General"]["nrLights"].as_int_or_die();

        // Lees kijkpunt voor eye-transformatie van richting
        vector<double> eyeValues = configuration["General"]["eye"].as_double_tuple_or_die();
        Vector3D eye = Vector3D::point(eyeValues[0], eyeValues[1], eyeValues[2]);

        for (int i = 0; i < nrLights; ++i) {
            std::string lightName = "Light" + std::to_string(i);
            Light light;

            // Probeer directioneel of puntlicht
            if (configuration[lightName]["infinity"].exists()) {
                bool isInfinite = configuration[lightName]["infinity"].as_bool_or_die();

                if (isInfinite) {
                    vector<double> dir = configuration[lightName]["direction"].as_double_tuple_or_die();
                    Vector3D li = Vector3D::vector(dir[0], dir[1], dir[2]);
                    Figure lightSource;
                    lightSource.points.push_back(li);

                    Matrix eyeMatrix = lightSource.eyePointTrans(eye);
                    lightSource.applyTransformation(eyeMatrix);

                    light.ldVector = lightSource.points[0];
                    light.ldDirectionLight = true;
                } else {
                    // Puntlicht (nog niet ondersteund, maar voorbereiden)
                    vector<double> location = configuration[lightName]["location"].as_double_tuple_or_die();
                    light.location = {location[0], location[1], location[2]};
                    light.ldPuntlicht = true;
                }
            }

            // Ambient light (altijd aanwezig of vereist)
            vector<double> amb = configuration[lightName]["ambientLight"].as_double_tuple_or_die();
            light.ambientLight = {amb[0], amb[1], amb[2]};

            // Diffuse light (optioneel)
            if (configuration[lightName]["diffuseLight"].exists()) {
                vector<double> diff = configuration[lightName]["diffuseLight"].as_double_tuple_or_die();
                light.diffuseLight = {diff[0], diff[1], diff[2]};
            }

            // Voeg licht toe aan lijst
            lights.push_back(light);
        }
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