// Headless evaluation of the calibration on the bundled 8 mm data set.
// It only uses the public classes of Code/ (nothing upstream is changed).
//
// Usage: evaluate <data dir> <experiment> <supp_fig3_8mm.csv> [repetitions for Fig. 5]
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "LoadSaveExperiments/LoadSaveExperiments.hpp"
#include "PixelGainCalibration/SourceOrientationEstimator.hpp"
#include "PixelGainCalibration/SuperPixelCalibration.hpp"

namespace
{
// Position in the super-pixel of the filters 135, 0, 90 and 45 (as in main.cpp)
const std::vector<int> FILTER_ORDER = {0, 1, 2, 3};
const char* const COLORS[3] = {"red", "green", "blue"};

struct Stat
{
    double mean;
    double sd;
};

struct Light
{
    Stat s0, aolp, dolp;
};

// Hides the (long) console output of the upstream classes
class Quiet
{
public:
    Quiet() : _old(std::cout.rdbuf(_sink.rdbuf())) {}
    ~Quiet() { std::cout.rdbuf(_old); }
    Quiet(const Quiet&) = delete;
    Quiet& operator=(const Quiet&) = delete;

private:
    std::ostringstream _sink;
    std::streambuf* _old;
};

double wrap180(double a)
{
    return a - 180.0 * std::round(a / 180.0);
}

Stat meanSd(const std::vector<double>& v)
{
    double m = 0;
    for (double x : v) m += x;
    m /= v.size();
    double s = 0;
    for (double x : v) s += (x - m) * (x - m);
    return {m, std::sqrt(s / v.size())};
}

// 0 red, 1 green, 2 blue: Bayer RG pattern of super-pixels
int colorOf(int spRow, int spCol)
{
    return (spRow % 2) + (spCol % 2);
}

// Stokes parameters of each super-pixel of one color (ideal-camera equations)
void lightMaps(const cv::Mat& raw, int color, std::vector<double>& s0, std::vector<double>& aolp, std::vector<double>& dolp)
{
    cv::Mat img;
    raw.convertTo(img, CV_64F);
    s0.clear();
    aolp.clear();
    dolp.clear();
    for (int i = 0; i + 1 < img.rows; i += 2)
    {
        for (int j = 0; j + 1 < img.cols; j += 2)
        {
            if (colorOf(i / 2, j / 2) != color) continue;
            const double i135 = img.at<double>(i, j);
            const double i0 = img.at<double>(i, j + 1);
            const double i90 = img.at<double>(i + 1, j);
            const double i45 = img.at<double>(i + 1, j + 1);
            const double S0 = 0.5 * (i135 + i0 + i90 + i45);
            const double S1 = i0 - i90;
            const double S2 = i45 - i135;
            s0.push_back(S0);
            aolp.push_back(0.5 * std::atan2(S2, S1) * 180.0 / CV_PI);
            dolp.push_back(std::sqrt(S1 * S1 + S2 * S2) / S0);
        }
    }
}

Light measure(const cv::Mat& raw, int color, double refAngle)
{
    std::vector<double> s0, aolp, dolp;
    lightMaps(raw, color, s0, aolp, dolp);
    for (double& a : aolp) a = wrap180(a - refAngle);
    Light l{meanSd(s0), meanSd(aolp), meanSd(dolp)};
    l.aolp.mean += refAngle;
    return l;
}

void print(const std::string& name, const Light& l)
{
    std::printf("  %-26s S0 %8.2f [%6.2f = %5.2f %%]  AoLP %7.3f [%.3f]  DoLP %.4f [%.4f]\n", name.c_str(),
        l.s0.mean, l.s0.sd, 100.0 * l.s0.sd / l.s0.mean, l.aolp.mean, l.aolp.sd, l.dolp.mean, l.dolp.sd);
    std::fflush(stdout);
}

void calibrate(SuperPixelCalibration& c, const std::vector<double>& angles, const std::vector<cv::Mat>& imgs, bool useGt)
{
    Quiet quiet;
    c.loadData(FILTER_ORDER, angles, imgs, useGt);
    c.computeCalibrationMatrices(true);
}

cv::Mat correct(SuperPixelCalibration& c, const cv::Mat& raw)
{
    cv::Mat in = raw.clone();
    cv::Mat out;
    c.correctImage(in, true, out);
    return out;
}
}  // namespace

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        std::cerr << "usage: evaluate <data dir> <experiment> <supp_fig3_8mm.csv> [repetitions]" << std::endl;
        return 2;
    }
    const std::string expDir = std::string(argv[1]) + "/" + argv[2];
    const int repetitions = argc > 4 ? std::stoi(argv[4]) : 5;

    LoadSaveExperiments loader;
    loader.loadExperiment(argv[1], argv[2]);
    const std::vector<double> angles = loader.getAngles();
    const std::vector<cv::Mat> imgs = loader.getImages();
    std::printf("[eval] %zu angles loaded from %s\n", angles.size(), expDir.c_str());
    if (angles.size() != 36) return 2;

    // ---- A: AoLP estimator against supplementary Fig. 3 -------------------
    std::map<int, double> paper;
    std::ifstream csv(argv[3]);
    std::string line;
    std::getline(csv, line);
    while (std::getline(csv, line))
    {
        const size_t comma = line.find(',');
        if (comma != std::string::npos) paper[std::stoi(line.substr(0, comma))] = std::stod(line.substr(comma + 1));
    }

    const SourceOrientationEstimator estimator(FILTER_ORDER, 50);
    std::vector<double> estimated;
    for (const cv::Mat& img : imgs) estimated.push_back(estimator.getLightSourceOrientation(img));

    std::printf("\n[A] AoLP estimator, error = estimate - estimate(0 deg) - filename angle [deg]\n");
    std::printf("  angle  estimate   error   paper    diff\n");
    double sumErr2 = 0, sumDiff2 = 0, maxErr = 0, maxDiff = 0, sumRaw2 = 0, maxRaw = 0;
    for (size_t k = 0; k < angles.size(); k++)
    {
        const double raw = wrap180(estimated[k] - angles[k]);
        const double err = wrap180(estimated[k] - estimated[0] - angles[k]);
        const double ref = paper.at(static_cast<int>(angles[k]));
        std::printf("  %5.0f  %8.3f  %6.3f  %6.3f  %6.3f\n", angles[k], estimated[k], err, ref, err - ref);
        sumErr2 += err * err;
        sumDiff2 += (err - ref) * (err - ref);
        sumRaw2 += raw * raw;
        maxErr = std::max(maxErr, std::abs(err));
        maxDiff = std::max(maxDiff, std::abs(err - ref));
        maxRaw = std::max(maxRaw, std::abs(raw));
    }
    const double rmsDiff = std::sqrt(sumDiff2 / angles.size());
    std::printf("  error: RMSE %.4f, max %.4f (without the 0 deg offset: RMSE %.4f, max %.4f)\n",
        std::sqrt(sumErr2 / angles.size()), maxErr, std::sqrt(sumRaw2 / angles.size()), maxRaw);
    std::printf("  difference to the paper's markers: RMS %.4f, max %.4f\n", rmsDiff, maxDiff);
    const bool passA = rmsDiff <= 0.05 && maxDiff <= 0.15 && maxErr <= 0.70;
    std::printf("[A] %s\n", passA ? "PASS" : "FAIL");

    // ---- B: calibration with 35 angles, held-out test image at 45 deg -----
    auto without = [&](double test, std::vector<double>& a, std::vector<cv::Mat>& im)
    {
        a.clear();
        im.clear();
        for (size_t k = 0; k < angles.size(); k++)
        {
            if (angles[k] == test) continue;
            a.push_back(angles[k]);
            im.push_back(imgs[k]);
        }
    };
    auto imageAt = [&](double a)
    {
        return imgs[std::find(angles.begin(), angles.end(), a) - angles.begin()];
    };

    std::vector<double> a35;
    std::vector<cv::Mat> i35;
    SuperPixelCalibration calib;
    without(45, a35, i35);
    const auto t0 = std::chrono::steady_clock::now();
    calibrate(calib, a35, i35, false);
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    const cv::Mat test45 = imageAt(45);
    const cv::Mat corr45 = correct(calib, test45);
    std::printf("\n[B] Calibration with 35 angles in %.1f s; held-out test image 45 deg; mean [SD] over the sensor\n", seconds);
    std::printf("  estimated light: S0 %.1f %.1f %.1f  DoLP %.4f %.4f %.4f (red, green, blue)\n",
        calib.getCalibrationS0()[0], calib.getCalibrationS0()[1], calib.getCalibrationS0()[2],
        calib.getCalibrationDoP()[0], calib.getCalibrationDoP()[1], calib.getCalibrationDoP()[2]);
    bool passB = false;
    for (int c = 0; c < 3; c++)
    {
        const Light u = measure(test45, c, 45);
        const Light k = measure(corr45, c, 45);
        print(std::string(COLORS[c]) + " uncalibrated", u);
        print(std::string(COLORS[c]) + " calibrated", k);
        if (c == 0)
        {
            passB = k.aolp.sd <= 0.30 && k.dolp.sd <= 0.010 && k.s0.sd / k.s0.mean <= 0.015 &&
                    k.aolp.sd < u.aolp.sd && k.dolp.sd < u.dolp.sd && k.s0.sd / k.s0.mean < u.s0.sd / u.s0.mean;
        }
    }
    std::printf("[B] %s (red channel)\n", passB ? "PASS" : "FAIL");

    // Temporal noise from the two frames of the test angle. The SD of the difference
    // of two frames, divided by 2, is the noise SD of their average.
    {
        const cv::Mat f1 = correct(calib, cv::imread(expDir + "/angle_45_sample_1.png", cv::IMREAD_UNCHANGED));
        const cv::Mat f2 = correct(calib, cv::imread(expDir + "/angle_45_sample_2.png", cv::IMREAD_UNCHANGED));
        std::vector<double> s1, a1, d1, s2, a2, d2;
        lightMaps(f1, 0, s1, a1, d1);
        lightMaps(f2, 0, s2, a2, d2);
        for (size_t k = 0; k < s1.size(); k++)
        {
            s1[k] -= s2[k];
            a1[k] = wrap180(a1[k] - a2[k]);
            d1[k] -= d2[k];
        }
        std::printf("  frame noise of the 2-frame test image (red): S0 %.2f, AoLP %.3f, DoLP %.4f\n",
            meanSd(s1).sd / 2, meanSd(a1).sd / 2, meanSd(d1).sd / 2);
    }

    // ---- Table II scenarios, test image 60 deg (no threshold) --------------
    std::printf("\n[Table II scenarios] held-out test image 60 deg, red channel, no threshold\n");
    const cv::Mat test60 = imageAt(60);
    without(60, a35, i35);
    print("SC1 uncalibrated", measure(test60, 0, 60));
    calibrate(calib, a35, i35, true);
    print("SC3 filename angles (SP)", measure(correct(calib, test60), 0, 60));
    std::vector<double> shifted = a35;
    for (double& a : shifted) a += 10.0;
    calibrate(calib, shifted, i35, true);
    print("SC4 filename angles + 10", measure(correct(calib, test60), 0, 70));
    calibrate(calib, a35, i35, false);
    print("SC5 full method", measure(correct(calib, test60), 0, 60));

    // ---- Fig. 5: number of samples (no threshold) --------------------------
    std::printf("\n[Fig. 5] N random calibration angles, test image 45 deg, red channel, %d runs per N, no threshold\n", repetitions);
    std::printf("      N   S0 mean  SD       AoLP mean  SD (min..max)          DoLP mean  SD\n");
    without(45, a35, i35);
    std::mt19937 rng(2022);
    for (int n : {3, 5, 10, 20, 35})
    {
        const int runs = n == 35 ? 1 : repetitions;
        double m[6] = {0, 0, 0, 0, 0, 0};
        double lo = 1e9, hi = 0;
        for (int r = 0; r < runs; r++)
        {
            std::vector<size_t> idx(a35.size());
            for (size_t k = 0; k < idx.size(); k++) idx[k] = k;
            std::shuffle(idx.begin(), idx.end(), rng);
            std::vector<double> a;
            std::vector<cv::Mat> im;
            for (int k = 0; k < n; k++)
            {
                a.push_back(a35[idx[k]]);
                im.push_back(i35[idx[k]]);
            }
            calibrate(calib, a, im, false);
            const Light l = measure(correct(calib, test45), 0, 45);
            const double v[6] = {l.s0.mean, l.s0.sd, l.aolp.mean, l.aolp.sd, l.dolp.mean, l.dolp.sd};
            for (int k = 0; k < 6; k++) m[k] += v[k] / runs;
            lo = std::min(lo, l.aolp.sd);
            hi = std::max(hi, l.aolp.sd);
        }
        std::printf("  %5d  %8.2f  %6.2f  %8.3f  %.3f (%.3f..%.3f)  %.4f  %.4f\n", n, m[0], m[1], m[2], m[3], lo, hi, m[4], m[5]);
        std::fflush(stdout);
    }

    std::printf("\n[eval] A %s, B %s\n", passA ? "PASS" : "FAIL", passB ? "PASS" : "FAIL");
    return passA && passB ? 0 : 1;
}
