#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include "TGraph.h"
#include "TCanvas.h"
#include "TLegend.h"
#include "TLatex.h"
#include "TF1.h"


double generate_Random_Double(double minValue, double maxValue) {
    return (maxValue - minValue) * ((double)std::rand() / RAND_MAX) + minValue;
}


double generate_Normal_Double(double mean, double sigma) {

    std::random_device rd;
    std::default_random_engine generator(rd());

    std::normal_distribution<double> distribution(mean, sigma);

    return distribution(generator);
}

//чтоб функция сама вызывалась в скрипте, определена ниже
void create_voltage_graph(const std::vector<double>& timeData, const std::vector<double>& voltageData, const std::vector<double>& aaa) {

    double time = 0;
    double voltage = 0;
    double integral = 0, baseline = -4.3, signalstart = 0, signalend = 0;
    double timeinterval = timeData[5] - timeData[4];
    double noise_coef = 1.75;



    auto minVoltageIterator = std::min_element(voltageData.begin(), voltageData.end());
    auto maxVoltageIterator = std::max_element(voltageData.begin(), voltageData.end());
    double peakValue = *minVoltageIterator;
    double reversepeakValue = *maxVoltageIterator;
    double amplitude = baseline - peakValue;


    TCanvas* canvas = new TCanvas("mainCanvas", "Voltage vs. Time", 800, 600);
    canvas->cd();


    TGraph* graph = new TGraph(timeData.size(), &timeData[0], &voltageData[0]);

    graph->GetXaxis()->SetTitle("Time, ns");
    graph->GetYaxis()->SetTitle("Voltage, mV");
    graph->Draw("AP");


    //







    //TLine* line1 = new TLine(timeData.front(), baseline, timeData.back(), baseline);
    TLine* line2 = new TLine(signalstart, reversepeakValue, signalstart, peakValue);

    TLine* line3 = new TLine(signalend, reversepeakValue, signalend, peakValue);



    canvas->Update();
    canvas->Modified();
    canvas->Draw();



}

//тут +- то, что было раньше, просто кидаю в поток данных файл, читаю его и заполняю векторы данными


void read_data_and_plot(string filename) {
    std::srand(static_cast<unsigned>(std::time(0)));
    double time, voltage;
    double cyclevoltage = 0;
    double cyclevoltage1 = 0;
    std::ifstream inputFile(filename);
    if (!inputFile.is_open()) {
        std::cerr << "Error: Could not open the input file." << std::endl;
        return;
    }

    std::string line;
    std::vector<double> timeData, voltageData;

    bool firstLineProcessed = false;
    double nsamples, time_period, trig_point, trigger_time, time_offset;
    std::vector<double> aaa;
    for (int i = 0; i < 6 && std::getline(inputFile, line); i++) {
        size_t p1 = line.find(',');
        size_t p2 = line.find(',', p1 + 1);
        size_t p3 = line.find(',', p2 + 1);
        size_t p4 = line.find(',', p3 + 1);
        if (line.substr(0, p1) == "\"Record Length\"") {
            nsamples = std::stoi(line.substr(p1 + 1));
        }

        if (line.substr(0, p1) == "\"Sample Interval\"") {
            time_period = std::stod(line.substr(p1 + 1, p2 - p1 + 1));
        }
        if (line.substr(0, p1) == "\"Trigger Point\"") {
            trig_point = std::stoi(line.substr(p1 + 1, p2 - p1 + 1));
        }
        if (line.substr(0, p1) == "\"Trigger Time\"") {
            trigger_time = std::stod(line.substr(p1 + 1, p2 - p1 + 1));
        }
        if (line.substr(0, p1) == "\"Horizontal Offset\"") {
            time_offset = std::stod(line.substr(p1 + 1, p2 - p1 + 1));
        }


    }
    aaa.push_back(nsamples);
    aaa.push_back(time_period);
    aaa.push_back(trig_point);
    aaa.push_back(trigger_time);
    aaa.push_back(time_offset);

    inputFile.seekg(0); //После предыд.цикла будет читаться строка 7. Это перенесет чтение в 1 строку.

    while (std::getline(inputFile, line)) {

        {
            size_t p1 = line.find(',');
            size_t p2 = line.find(',', p1 + 1);
            size_t p3 = line.find(',', p2 + 1);
            size_t p4 = line.find(',', p3 + 1);
            if (p4 != -1) {
                time = std::stod(line.substr(p3 + 1, p4 - p3 + 1));
                voltage = std::stod(line.substr(p4 + 1, 10));
                timeData.push_back(time * 1.e9);
                voltageData.push_back(voltage * 1.e3);
            }
        }


    }


    double mean = -4.3;
    double sigma = (-3.) / 6.0;
    //Часть ниже отвечает за моделирование.
 /*
    for (int j = 0; j < voltageData.size(); j++) {
        if (timeData[j] > 0 && timeData[j] < 20.) {
            if (timeData[j] < 10.) {

                cyclevoltage -= 20.e-3;
                double normal = generate_Normal_Double(mean, sigma);
                voltageData[j] = cyclevoltage + normal;
                //cout << normal << endl;
            }
            else {

                double normal = generate_Normal_Double(mean, sigma);
                cyclevoltage += 20e-3;
                voltageData[j] = cyclevoltage + normal;

            }
        }
        else {
            voltageData[j] = generate_Normal_Double(mean, sigma);
            cyclevoltage1 = voltageData[j];
        }
        //cout << voltageData[j] << endl;
    }
  */
    create_voltage_graph(timeData, voltageData, aaa);
}
void C2_spe_t01_00000() {
    read_data_and_plot("C2_spe_t01_00000.txt");
}


void sim() {
    int a = 0;
    TH1F* hist = new TH1F("hist", "amplitudes", 100, 10, 30);
    while (a <= 1000000) {
        hist->Fill(generate_Normal_Double(8, 1) + generate_Normal_Double(10, 2) + generate_Normal_Double(5, 1));
        a++;
    }
    hist->Draw();
}