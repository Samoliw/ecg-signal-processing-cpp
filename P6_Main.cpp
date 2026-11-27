#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>
#include <array>
#include "iir1-master/Iir.h"// Include the IIR filter library

using namespace std;

// Define a constant PRINTALL
#define PRINTALL -1


bool FileExists(const string &filename)
{
    ifstream file(filename);
    return file.is_open() && file.good();
}


void printVector(const vector<array<float, 2>> &inputData, int maxPrintLines = PRINTALL)
{
    int lines = (maxPrintLines == PRINTALL || maxPrintLines > inputData.size()) ? inputData.size() : maxPrintLines;
    for (int i = 0; i < lines; i++)
        cout << i << ": " << inputData[i][0] << " " << inputData[i][1] << endl;
}


// 
// TASK 1: Static class for signal preprocessing

class SignalPreprocessing 
{
public:
  
    static vector<array<float, 2>> replaceMissingValues(vector<array<float, 2>> inputData)
    {
        for (size_t i = 0; i < inputData.size(); i++)
        {
            if (inputData.at(i)[1] == -1) 
            {
                cout << "Found Missing Value at time " << inputData.at(i)[0] << " s." << endl;
                inputData.at(i)[1] = 0;
            }
        }
        return inputData;
    }

    static vector<array<float, 2>> replaceSpikeArtifacts(vector<array<float, 2>> inputData)
    {
        for (size_t i = 0; i < inputData.size(); i++)
        {
            if ((inputData.at(i)[1] >= 3.0) || (inputData.at(i)[1] <= -0.5)) 
            {
                cout << "Found Spike Artifact at time " << inputData.at(i)[0] << " s." << endl;
                inputData.at(i)[1] = 0;
            }
        }
        return inputData;
    }


    static void removeDC(vector<array<float, 2>> &inputData)
    {
        float sum = 0.0;
        for (size_t i = 0; i < inputData.size(); i++)
        {
            sum += inputData.at(i)[1];
        }
        float mean = sum / inputData.size();

        for (array<float, 2> &value : inputData)
        {
            value[1] -= mean;
        }
    }

    // High frequency noise elimination (Lowpass Filter)
    static vector<array<float, 2>> lowPassFilter(const vector<array<float, 2>> &inputData, float cutoffFrequency, float sampleRate)
    {
        const int filterOrder = 4;
        Iir::Butterworth::LowPass<filterOrder> lowpass; // Corrected filter type

        lowpass.setup(sampleRate, cutoffFrequency);

        vector<array<float, 2>> filteredData;
        for (const auto &value : inputData)
        {
            float filteredValue = lowpass.filter(value[1]);
            filteredData.push_back({value[0], filteredValue});
        }
        return filteredData;
    }

    // Baseline drift/wander elimination (Highpass Filter)
    static vector<array<float, 2>> highPassFilter(const vector<array<float, 2>> &inputData, float cutoffFrequency, float sampleRate)
    {
        const int filterOrder = 4;
        Iir::Butterworth::HighPass<filterOrder> highpass; // Corrected filter type

        highpass.setup(sampleRate, cutoffFrequency);

        vector<array<float, 2>> filteredData;
        for (const auto &value : inputData)
        {
            float filteredValue = highpass.filter(value[1]);
            filteredData.push_back({value[0], filteredValue});
        }
        return filteredData;
    }

    // Identifies local maxima above 0.5 to detect R-peaks
    static vector<array<float, 2>> estimatePeaks(vector<array<float, 2>> inputData)
    {
        vector<array<float, 2>> peaks;
        for (size_t i = 1; i < inputData.size() - 1; i++)
        {
            if (inputData.at(i)[1] > inputData.at(i - 1)[1] && inputData.at(i)[1] > inputData.at(i + 1)[1])
            {
                if (inputData.at(i)[1] > 0.5)
                {
                    array<float, 2> peak = {inputData.at(i)[0], inputData.at(i)[1]};
                    peaks.push_back(peak);
                }
            }
        }
        return peaks;
    }
};


// 
// TASK 2: Class for handling ECG Data parsing and pipelines

class ECGData
{
private:
    string filename;
    vector<array<float, 2>> data;
    vector<array<float, 2>> peaks;
    float meanHeartRate;

public:
    // Parametrized Constructor
    ECGData(string filename) : filename(filename), meanHeartRate(0.0) {}

    // Read ecg text files
    void readECGFile()
    {
        ifstream inputFile(filename);
        string line;
        data.clear();

        int skipLine = 4;
        while (getline(inputFile, line))
        {
            if (skipLine > 0)
            {
                skipLine--;
                continue;
            }

            float value1, value2;
            istringstream iss(line);
            if (iss >> value1 >> value2)
            {
                array<float, 2> valueLine = {value1, value2};
                data.push_back(valueLine);
            }
        }
    }

    // Preprocessing pipeline executing 
    void preprocess(float lowCutoffFrequency, float highCutoffFrequency, float sampleRate)
    {
        //  Correct bad artifacts
        data = SignalPreprocessing::replaceMissingValues(data);
        data = SignalPreprocessing::replaceSpikeArtifacts(data);

        //  Remove DC offset
        SignalPreprocessing::removeDC(data);

        // Apply Lowpass (to remove high-freq noise using highCutoffFrequency)
        data = SignalPreprocessing::lowPassFilter(data, highCutoffFrequency, sampleRate);

        //  Apply Highpass (to remove baseline wander using lowCutoffFrequency)
        data = SignalPreprocessing::highPassFilter(data, lowCutoffFrequency, sampleRate);

        //  Estimate R-Peaks
        peaks = SignalPreprocessing::estimatePeaks(data);
    }

    // Calculates and saves average heart rate in BPM
    float calculateHeartRate()
    {
        if (data.empty()) return 0.0;
        
        float totalTime = data.back()[0]; 
        meanHeartRate = peaks.size() * 60.0f / totalTime;
        return meanHeartRate;
    }

    void plotECGData(const vector<array<float, 2>> &signal, const vector<array<float, 2>> &peakList)
    {
        FILE *gp = popen("gnuplot -persistent", "w");
        if (!gp)
        {
            perror("popen");
            return;
        }

        fprintf(gp, "set title 'ECG Data with Detected Peaks'\n");
        fprintf(gp, "set xlabel 'Time (s)'\n");
        fprintf(gp, "set ylabel 'Amplitude'\n");
        fprintf(gp, "set grid\n");
        fprintf(gp, "plot '-' with lines lt rgb 'blue' lw 1 title 'ECG Data', '-' with points pt 7 ps 1.5 lt rgb 'red' title 'Peaks'\n");

        for (const auto &value : signal)
        {
            fprintf(gp, "%f %f\n", value[0], value[1]);
        }
        fprintf(gp, "e\n");

        for (const auto &peak : peakList)
        {
            fprintf(gp, "%f %f\n", peak[0], peak[1]);
        }
        fprintf(gp, "e\n");

        fflush(gp);
        pclose(gp);
    }

   
    void plotECGData(const vector<array<float, 2>> &signal)
    {
        FILE *gp = popen("gnuplot -persistent", "w");
        if (!gp)
        {
            perror("popen");
            return;
        }

        fprintf(gp, "set title 'ECG Data'\n");
        fprintf(gp, "set xlabel 'Time (s)'\n");
        fprintf(gp, "set ylabel 'Amplitude'\n");
        fprintf(gp, "set grid\n");
        fprintf(gp, "plot '-' with lines lt rgb 'blue' lw 1 title 'ECG Data'\n");

        for (const auto &value : signal)
        {
            fprintf(gp, "%f %f\n", value[0], value[1]);
        }
        fprintf(gp, "e\n");

        fflush(gp);
        pclose(gp);
    }

  
    const vector<array<float, 2>>& getData() const { return data; }
    const vector<array<float, 2>>& getPeaks() const { return peaks; }
};


// 
// TASK 3: Main execution program testing all database files

int main()
{
    vector<string> filenames = {"ECG_Data/ECG_data_ABCDE.txt",
                                "ECG_Data/ECG_data_AO9T.txt",
                                "ECG_Data/ECG_data_AX8T.txt",
                                "ECG_Data/ECG_data_BH93.txt",
                                "ECG_Data/ECG_data_CZ76.txt",
                                "ECG_Data/ECG_data_MXI5.txt",
                                "ECG_Data/ECG_data_YJ8U.txt"}; 

    for (const auto &filename : filenames)
    {
        if (!FileExists(filename))
        {
            cerr << "File " << filename << " does not exist." << endl;
            continue; 
        }

        cout << "Processing file: " << filename << endl;

        ECGData ecg(filename);
        ecg.readECGFile();

        float lowCutoffFrequency = 0.5;   
        float highCutoffFrequency = 40.0; 
        float sampleRate = 500.0;         
        
        ecg.preprocess(lowCutoffFrequency, highCutoffFrequency, sampleRate);

        printVector(ecg.getData(), 10);

        float heartRate = ecg.calculateHeartRate();
        cout << "Mean Heart Rate: " << heartRate << " bpm" << endl;

        // Visual Verification
        ecg.plotECGData(ecg.getData(), ecg.getPeaks());

        cout << "Finished processing file: " << filename << "\n-----------------------------" << endl;
    }

    return 0;
}