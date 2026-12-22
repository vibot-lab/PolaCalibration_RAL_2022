// LD_PRELOAD replacement of the four HighGUI calls of Code/main.cpp: instead of
// opening windows and waiting for a key, each image is written as a PNG file in
// the directory given by HEADLESS_OUT. The upstream program itself is unchanged.
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>

namespace cv
{
void namedWindow(const String&, int) {}

void imshow(const String& name, InputArray image)
{
    const char* dir = std::getenv("HEADLESS_OUT");
    std::string file = name;
    std::replace(file.begin(), file.end(), ' ', '_');
    file = std::string(dir ? dir : ".") + "/" + file + ".png";
    const bool ok = imwrite(file, image.getMat());
    std::cout << "[headless] " << (ok ? "wrote " : "could not write ") << file << std::endl;
}

int waitKey(int)
{
    return 27;
}

void destroyAllWindows() {}
}  // namespace cv
