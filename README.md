# ECG Signal Processing System

## Project Overview

This project implements an ECG (Electrocardiogram) signal processing system using C++.

It processes ECG recordings to remove noise and artifacts, detect R-peaks, and calculate the average heart rate.

## Features

- ECG data file reading and parsing
- Missing value replacement
- Spike artifact removal
- DC offset removal
- Low-pass filtering
- High-pass filtering
- R-peak detection
- Average heart rate calculation (BPM)
- ECG signal visualization using Gnuplot

## Technologies Used

- C++
- C++17
- IIR digital filter library
- Gnuplot

## Project Structure

```text
ECG-Signal-Processing/
├── src/
├── data/
├── external/
├── docs/
├── README.md
└── .gitignore
```

## Signal Processing Parameters

| Parameter | Value |
|---|---:|
| Sampling rate | 500 Hz |
| Low-pass cutoff | 40 Hz |
| High-pass cutoff | 0.5 Hz |
| Filter order | 4 |

## Compilation

Compile the project using:

```bash
g++ -std=c++17 -I iir1-master -o P6_Main.exe P6_Main.cpp iir1-master/iir/*.cpp
```

## Execution

```bash
./P6_Main.exe
```

## Output

The program displays processed ECG data, calculates the mean heart rate in beats per minute (BPM), and visualizes ECG signals with detected R-peaks.

## Note

This project is intended for educational and signal-processing purposes. It is not a medical diagnostic tool.
