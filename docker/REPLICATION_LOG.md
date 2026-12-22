---
venue: RAL
year: 2022
repo: vibot-lab__PolaCalibration_RAL_2022
url: https://github.com/vibot-lab/PolaCalibration_RAL_2022
commit: 2aad376
paper: A Practical Calibration Method for RGB Micro-Grid Polarimetric Cameras
languages: C++
ros: none
upstream_docker: none
replication_files: Dockerfile, docker/run_demo.sh, docker/evaluate.cpp, docker/headless_highgui.cpp, docker/supp_fig3_8mm.csv
base_image: ubuntu:20.04
gpu_required: "no"
data: bundled (36 polarizer angles x 2 frames with the 8 mm lens, 0.6 GB; one street image)
demo: "Unmodified upstream program without a display; AoLP estimator against the 36 points of supplementary Fig. 3; calibration with 35 angles tested on a held-out angle; Table II scenarios; effect of the number of samples (Fig. 5)"
run_command: docker build -t osrr/vibot-lab__polacalibration_ral_2022:demo . && docker run --rm osrr/vibot-lab__polacalibration_ral_2022:demo
result: partial
result_detail: "AoLP estimator reproduces supplementary Fig. 3 (8 mm lens): 36 angles, RMS difference 0.0065 deg, max 0.0145 deg, max error 0.646 deg (paper < 0.65). Calibration, red channel, held-out 45 deg image: S0 SD 5.01 % to 0.68 % (paper, 16 mm lens: 4.6 % to 0.65 %), AoLP SD 0.992 to 0.456 deg (paper 0.48 to 0.14), DoLP SD 0.0076 to 0.0121 (paper 0.006 to 0.003); the AoLP and DoLP limits set before the runs are not met, demo prints FAIL; the 16 mm data of the main text are not released"
fixes: windows of main.cpp replaced at run time by an LD_PRELOAD library that writes PNG files; own evaluation program because the repo has none; no build fix needed on Ubuntu 20.04
image_size: 1.69 GB
build_minutes: 1.5
work_minutes: 16
date: "2026-12-21"
---

## Summary

The repository has the C++ calibration code of the paper and one calibration set (36 angles, 2 frames each) taken
with an **8 mm lens**. The main text uses a 16 mm lens and 10 frames per angle, and those images are not released. The
supplementary material has one result for the 8 mm lens: the error curve of the AoLP estimator (Fig. 3).

- That curve is reproduced: all 36 points agree with the published markers within 0.015 deg.
- The calibration makes the intensity uniform as in the paper (SD 5.01 % to 0.68 %) and halves the spread of the AoLP
  (0.99 to 0.46 deg), but it does not reach the limits I set from the 16 mm results, and the spread of the DoLP grows.

One of the two valid checks fails, so the demo prints `RESULT: FAIL` and the result is **partial**.

## Repository

- Commit `2aad376` (2022-09-13). Paper: RA-L 7(4), 2022, DOI 10.1109/LRA.2022.3192655, arXiv 2208.13485.
- `Code/`: C++11, CMake, OpenCV 4. `main.cpp` calibrates with `data/experiment_1`, corrects
  `data/testing_images/cars_1.png` and shows two AoLP windows. There is no evaluation code.
- `Code/data/experiment_1/camera_params.txt`: "Dist to plate: 20.5 cm, F-number: 3, Exp Time 20mS, Lens: 8mm".

## Steps

1. Read the paper, the supplementary PDF and the code. Read the 36 "Real data" markers of supplementary Fig. 3
   (title "AoLP estimator error - 8mm lens") from the PDF vectors with `pdftocairo -svg`; the grid lines give the
   scale (fit residual 2e-5 deg). The plotted error is 0 at 0 deg, which matches the "Corrected angle" printed by
   `SuperPixelCalibration::loadData` (estimate minus the estimate at 0 deg).
2. Wrote the pass criterion before the first build:

   > Bundled data: 36 angles x 2 frames, lens 8 mm, F3, 20 ms (`camera_params.txt`). The paper's main text uses a 16 mm lens (not released) and 10 frames per angle; supplementary Fig. 3 uses the 8 mm lens.
   >
   > - A. AoLP estimator, against the 36 'Real data' markers of supplementary Fig. 3 (8 mm), digitised from the PDF vectors; error = estimate - estimate(0 deg) - filename angle. RMS difference <= 0.05 deg, largest difference <= 0.15 deg, largest |error| <= 0.70 deg (paper: < 0.65).
   > - B. Calibration with the other 35 angles, red channel, whole sensor, test image 45 deg (paper Fig. 6: 43 deg, 16 mm lens, AoLP SD 0.48 -> 0.14 deg, DoLP SD 0.006 -> 0.003, S0 SD 61.7 -> 9.3 = 4.6 % -> 0.65 %). Pass: calibrated AoLP SD <= 0.30 deg, DoLP SD <= 0.010, S0 SD <= 1.5 % of the mean, and each SD below the uncalibrated one. Looser than the paper because only 2 frames per angle are shipped instead of 10.
   > - C. `cars_1.png` through the unmodified upstream program: each AoLP map (original, corrected) is closer (median circular difference) to its own image in `images/00_*_AoLP.png` than to the other one.
   > - Reported without a threshold: Table I/II scenarios at 60 deg, Fig. 5 (SD against number of samples), run time.

3. Build on `ubuntu:20.04` (tested by the authors): no error, 3 jobs, `--cpus=3` for all runs.
4. `main.cpp` needs a display and waits for a key. `docker/headless_highgui.cpp` replaces `namedWindow`, `imshow`,
   `waitKey` and `destroyAllWindows` with `LD_PRELOAD`; the upstream binary is not changed.
5. First run: A PASS, B FAIL, C PASS. **Check C was then withdrawn as invalid**, although it passed: looking at the
   images showed that `images/00_*_AoLP.png` (a street with a parked car) is not the scene of `cars_1.png` (a road with
   trees), so the comparison meant nothing (median differences of 25 to 33 deg). It is no longer in the demo. A and B
   were not changed.
6. Checked B with a separate NumPy version of the method: AoLP SD 0.455 deg, DoLP SD 0.0122, S0 SD 0.68 % (C++:
   0.456, 0.0121, 0.68 %). The FAIL is not caused by the evaluation program or by the upstream C++ code.
7. Rebuilt without check C and ran again: all numbers identical to the first run.

## Result

| Quantity | Paper | Here |
| --- | --- | --- |
| AoLP estimator, 8 mm lens (supp. Fig. 3), 36 points | digitised markers | RMS difference 0.0065 deg, max 0.0145 deg |
| Largest AoLP estimator error, 8 mm lens (supp. text) | < 0.65 deg | 0.646 deg |
| RMSE of the AoLP estimator (Fig. 4) | 0.3316 deg (16 mm) | 0.3475 deg (8 mm) |
| S0 SD / mean, red, before -> after | 61.73/1336.3 = 4.6 % -> 9.30/1437.1 = 0.65 % (16 mm, supp. Fig. 6) | 5.01 % -> 0.68 % |
| AoLP SD, red, before -> after | 0.48 -> 0.14 deg (16 mm, Fig. 6) | 0.992 -> **0.456 deg** (limit 0.30) |
| DoLP SD, red, before -> after | 0.006 -> 0.003 (16 mm, Fig. 6) | 0.0076 -> **0.0121** (limit 0.010) |
| Table II SC1 (uncalibrated), 60 deg, AoLP / DoLP SD | 0.416 / 0.0033 | 0.921 / 0.0070 |
| Table II SC3 (angles from the filter) | 0.125 / 0.0045 | 0.423 / 0.0135 |
| Table II SC4 (angles shifted by 10 deg) | 0.125 / 0.0044, mean + 10.00 deg | 0.423 / 0.0135, mean + 10.00 deg |
| Table II SC5 (full method) | 0.126 / 0.0044 | 0.425 / 0.0135 |
| Run time | 8 s for 73 samples (i7-10850H) | 11.2 and 12.1 s for 72 images (whole program, 3 CPUs) |

As in Table II, estimating the angles (SC5) is as good as reading them from the filter (SC3). In Table II the DoLP SD
also grows after calibration (0.0033 to 0.0044), unlike in Fig. 6.

Output of the second run (identical to the first):

```
[A] AoLP estimator, error = estimate - estimate(0 deg) - filename angle [deg]
  angle  estimate   error   paper    diff
      0     0.376   0.000   0.000   0.000
      5     5.168  -0.208  -0.200  -0.008
     10    10.127  -0.249  -0.245  -0.004
     15    15.038  -0.338  -0.337  -0.001
     20    19.923  -0.453  -0.447  -0.006
     25    24.885  -0.492  -0.485  -0.007
     30    29.944  -0.432  -0.422  -0.010
     35    34.976  -0.401  -0.400  -0.001
     40    40.086  -0.291  -0.286  -0.005
     45    45.312  -0.064  -0.067   0.003
     50    50.362  -0.014  -0.004  -0.010
     55    55.435   0.059   0.068  -0.009
     60    60.586   0.210   0.213  -0.003
     65    65.540   0.164   0.164   0.000
     70    70.485   0.108   0.115  -0.007
     75    75.466   0.089   0.085   0.004
     80    80.255  -0.121  -0.118  -0.003
     85    85.207  -0.169  -0.171   0.002
     90    90.102  -0.275  -0.266  -0.009
     95    95.031  -0.345  -0.345   0.000
    100    99.907  -0.470  -0.460  -0.010
    105   104.986  -0.390  -0.387  -0.003
    110   109.971  -0.405  -0.394  -0.011
    115   115.047  -0.329  -0.344   0.015
    120   120.058  -0.318  -0.313  -0.005
    125   125.195  -0.181  -0.188   0.007
    130   130.367  -0.009  -0.007  -0.002
    135   135.575   0.199   0.199  -0.000
    140   140.809   0.433   0.420   0.013
    145   145.919   0.543   0.544  -0.001
    150   150.968   0.592   0.583   0.009
    155   156.022   0.646   0.640   0.006
    160   160.980   0.603   0.610  -0.007
    165   165.893   0.517   0.521  -0.004
    170   170.714   0.338   0.336   0.002
    175   175.689   0.313   0.309   0.004
  error: RMSE 0.3475, max 0.6457 (without the 0 deg offset: RMSE 0.4883, max 1.0220)
  difference to the paper's markers: RMS 0.0065, max 0.0145
[A] PASS
[B] Calibration with 35 angles in 6.5 s; held-out test image 45 deg; mean [SD] over the sensor
  estimated light: S0 2774.2 2998.4 699.1  DoLP 0.9837 0.9942 0.9728 (red, green, blue)
  red uncalibrated           S0  2539.75 [127.20 =  5.01 %]  AoLP  45.406 [0.992]  DoLP 0.9765 [0.0076]
  red calibrated             S0  2771.01 [ 18.73 =  0.68 %]  AoLP  45.398 [0.456]  DoLP 0.9726 [0.0121]
  green uncalibrated         S0  2768.79 [135.15 =  4.88 %]  AoLP  45.196 [1.047]  DoLP 0.9788 [0.0076]
  green calibrated           S0  2994.29 [ 19.61 =  0.65 %]  AoLP  45.410 [0.441]  DoLP 0.9839 [0.0121]
  blue uncalibrated          S0   650.21 [ 30.88 =  4.75 %]  AoLP  45.204 [1.176]  DoLP 0.9691 [0.0134]
  blue calibrated            S0   697.83 [  8.92 =  1.28 %]  AoLP  45.429 [0.628]  DoLP 0.9654 [0.0169]
[B] FAIL (red channel)
  frame noise of the 2-frame test image (red): S0 16.78, AoLP 0.252, DoLP 0.0061
[Table II scenarios] held-out test image 60 deg, red channel, no threshold
  SC1 uncalibrated           S0  2532.30 [124.95 =  4.93 %]  AoLP  60.528 [0.921]  DoLP 0.9856 [0.0070]
  SC3 filename angles (SP)   S0  2768.66 [ 19.14 =  0.69 %]  AoLP  60.030 [0.423]  DoLP 0.9815 [0.0135]
  SC4 filename angles + 10   S0  2768.66 [ 19.14 =  0.69 %]  AoLP  70.030 [0.423]  DoLP 0.9815 [0.0135]
  SC5 full method            S0  2773.17 [ 19.15 =  0.69 %]  AoLP  60.444 [0.425]  DoLP 0.9780 [0.0135]
[Fig. 5] N random calibration angles, test image 45 deg, red channel, 5 runs per N, no threshold
      N   S0 mean  SD       AoLP mean  SD (min..max)          DoLP mean  SD
      3   2768.14   58.78    45.713  1.224 (0.420..1.868)  0.9764  0.0431
      5   2772.18   40.44    45.619  0.921 (0.365..2.427)  0.9884  0.0298
     10   2770.23   22.59    45.498  0.585 (0.330..1.257)  0.9755  0.0160
     20   2769.61   20.15    45.441  0.544 (0.470..0.650)  0.9742  0.0148
     35   2771.01   18.73    45.398  0.456 (0.456..0.456)  0.9726  0.0121
[eval] A PASS, B FAIL
[demo] RESULT: FAIL
```

Why B is worse than the paper is not established. What was measured:

- Frame noise explains part of it: 0.252 deg and 0.0061 for the average of 2 frames; with 10 frames it would be about
  0.11 deg and 0.003. Without the noise, about 0.38 deg and 0.010 remain.
- The rest is smooth over the sensor (SD of 32 x 32 super-pixel means: 0.367 deg, 0.0100) and is similar for images that
  are in the calibration set, so the data depart from the model (constant uniform light, linear pixels).
- The measured intensity is not constant over the 36 samples: 2.0 % peak to peak at the centre and up to 10 % in one
  part of the image. Equalising it (globally or locally) did not reduce the spread (0.455 and 0.559 deg), so this is
  not shown to be the cause. Is the 8 mm lens at 20.5 cm from the light too wide for a uniform source? Not confirmed.

## How to reproduce

```bash
git clone -b osrr-replication https://github.com/OpenSourceRoboticsRepos/vibot-lab__PolaCalibration_RAL_2022.git
cd vibot-lab__PolaCalibration_RAL_2022
docker build -t polacalibration .
docker run --rm polacalibration          # about 2.5 min on 3 CPU cores, 5 GB of RAM, exit code 1 (check B fails)
# keep the AoLP images of cars_1.png
mkdir -p out && chmod a+w out
docker run --rm -e OUT_DIR=/out -v "$PWD/out:/out" polacalibration
```

## Limitations / notes

- Not reproduced: all results with the 16 mm lens (Figs. 4 to 6, Tables I and II) on the authors' data, Table II SC2
  (fixed S0 and DoLP; the public classes have no option for it), the shape-from-polarization and disparity examples.
- The limits of B come from the 16 mm results and were a guess for the 8 mm lens; the paper gives no calibrated
  numbers for this lens.
- `SuperPixelCalibration.cpp:231-237`: for an even number of values, the second `nth_element` places element `n - 1`,
  but the code then averages element `n + 1`, which is not a middle value. Also the DoLP used is the one of the pixel
  with the median S0, not the median DoLP as in the paper (0.980 to 0.984 here; the median is 0.987 in the NumPy
  version). Both only scale S0 and DoLP; they do not change the relative spread.
- In `cars_1.png` 27 % of the raw pixels are saturated (4095). After the correction the saturated sky shows a smooth
  AoLP gradient that is not a measurement.
- The images in `images/` are not made from the bundled `cars_1.png`.
- The caption of supplementary Fig. 3 says "lens 1", which is the 16 mm lens in the text; the title of the plot says
  8 mm, and the bundled 8 mm images reproduce its points.
- With few samples the spread depends strongly on which angles are chosen (N = 5: AoLP SD 0.37 to 2.43 deg over 5
  random sets); the paper recommends at least 5 samples and reports stable values from 10.

## Reviewer note (2026-12-21)

- Checked against the raw logs of both runs and of the separate NumPy check: check A (supplementary Fig. 3), check B, the Table II scenarios and the noise figures agree with the text; both runs give the same numbers. The averaging of element `n + 1` in `SuperPixelCalibration.cpp:231-237` is confirmed in the source.
- The result stays `partial`: one supplementary figure is reproduced closely, but the main results use 16 mm data that are not released, and check B fails.
- Check C passed before it was withdrawn, so removing it did not turn a FAIL into a PASS. The limits of check B were extrapolated from another lens; its FAIL does not show that the paper's 16 mm numbers are wrong.
