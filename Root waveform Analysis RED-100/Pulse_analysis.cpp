#include <iostream>
#include <cstdlib>
#include <ctime>
#include <random>
#include <cmath>
#include <vector>

using namespace std;

double generate_Normal_Double(double mean, double sigma) {
    std::random_device rd;
    std::default_random_engine generator(rd());
    std::normal_distribution<double> distribution(mean, sigma);
    return distribution(generator);

}
// This class contains recorded signal waveform as a series of voltage data
// points sampled at regular intervals.
struct waveform {
    // unsigned nsamples; // provided by data vector length
    double time_offset; // time = time_period * sample + time_offset  // adc снимает sample через равные промежутки
    double time_period;//             time_period  sample number //time_offset- загружается с файла, время до нуля
    // double volt_offset; // voltage = volt_gain * adc + volt_offset
    // double volt_gain;
    double trig_time;   // trigger location, usually around 0. time
    // условно положение пика(то, когда осциллограф посчитал, что событие есть)
    std::vector<double> times;
    std::vector<double> voltages;

    int nsamples() const  //число сэмплов
    {
        int nsamples = voltages.size();
        return nsamples;
    }


    int time2sample(double t) const     //время->сэмпл
    {
        int sample_number = static_cast<int>((t - time_offset) / time_period); //floor() - округление
        return sample_number;
    }
    double sample2time(int i) const      //на вход- номер сэмпла, на выходе - время в с
    {
        return i * time_period + time_offset;
    }
    // int voltage2adc(double v) const;
    // double adc2voltage(int d) const;

    int min_pos(int begin = 0, int end = -1) const // std::min_element
    {
        auto it = std::min_element(voltages.begin() + begin, (end == -1 ? voltages.end() : voltages.begin() + end));
        return it - voltages.begin();
    }
    int max_pos(int begin = 0, int end = -1) const // std::max_element   min_pos- указывают на элемент в массиве. нужно на выходе получить номер элемента в массиве
    {
        auto it1 = std::max_element(voltages.begin() + begin, (end == -1 ? voltages.end() : voltages.begin() + end));
        return it1 - voltages.begin();
    }
    using cmp_func = bool(double); // v
    using cmp_func2 = bool(double); // t, v


    int find(int begin = 0, int end = -1, cmp_func* cmp = nullptr) const // std::find_if  //ищет любые вещи, которые находятся при каком-то условии внутри функции //2 позиции для полувысоты в предыдущем коде можно реализовать здесь
    {
        if (begin < end || end == -1) {
            auto it2 = std::find_if(voltages.begin() + begin, (end == -1 ? voltages.end() : voltages.begin() + end), cmp); //https://en.cppreference.com/w/cpp/algorithm/find
            return it2 - voltages.begin();
        }
        else {
            auto it2 = std::find_if(voltages.rbegin() + (voltages.size() - begin), (end == -1 ? voltages.rend() : voltages.rbegin() + (voltages.size() - end)), cmp); //https://en.cppreference.com/w/cpp/algorithm/find
            //cout << begin << "    " << end << "    " << *it2 << "    "<< it2 - voltages.rbegin()<<endl;
            return voltages.size() - (it2 - voltages.rbegin());
        }
    }

    double sum(int begin = 0, int end = -1) const // std::accummulate - прочитать
    {
        double sum_ = accumulate(voltages.begin() + begin, (end == -1) ? voltages.end() : voltages.begin() + end, 0.);
        return sum_;
    }
    // double rms(int begin = 0, int end = -1) const;

    friend ostream& operator<<(ostream& os, const waveform& wf) {
        os << "time offset = " << wf.time_offset << " s" << endl;
        os << "time_period = " << wf.time_period << " s" << endl;
        os << "trigger time = " << wf.trig_time << " s" << endl;
        os << "number of samples = " << wf.nsamples() << endl;
        os << "voltage integral = " << wf.time_period * wf.sum(0, -1) << " V*s" << endl;
        //printf("voltage integral = %.3d V*s", wf.sum(0, -1));
        //os << wf.time_offset << endl;
        //os << wf.time_offset << endl;
        //os << wf.time_offset << endl;

        return os;
    }
};


double _cmp_1_threshold = 0.;
bool cmp_1(double v)
{
    return v > _cmp_1_threshold;
}
double _cmp_2_threshold = 0.;
bool cmp_2(double v)
{
    return v <= _cmp_2_threshold;
}


// This class contains measured parameters for a signal pulse

//изменить методы на значения(вернуть как было)
struct pulse {
    double baseline;
    double noise;
    double amplitude;
    double area;
    double left;      // start time
    double right;     // end time
    double peak;
    double width;     // full width at half maximum (FWHM)
    double baseline2;
    double peak_volt;
    friend ostream& operator<<(ostream& os, const pulse& pls) {
        os << "baseline = " << pls.baseline << " V" << endl;
        os << "noise = " << pls.noise << " V" << endl;
        os << "impulse amplitude = " << pls.amplitude << " V" << endl;
        os << "impulse area = " << pls.area << endl;
        os << "t_left = " << pls.left << " s" << endl;
        os << "t_right = " << pls.right << " s" << endl;
        os << "peak time = " << pls.peak << " s" << endl;
        os << "FWHM = " << pls.width << " s" << endl;
        return os;
    }
};

waveform read_waveform(const std::string& file_name) {
    //cout << "open" << endl;
    waveform wf;
    ifstream inputFile(file_name);
    if (!inputFile.is_open()) {
        cerr << &file_name << "has not been opened" << endl;
        return wf;
    }
    double time, voltage;
    string line;
    for (int i = 0; i < 6 && std::getline(inputFile, line); i++) {
        size_t p1 = line.find(',');
        size_t p2 = line.find(',', p1 + 1);
        size_t p3 = line.find(',', p2 + 1);
        size_t p4 = line.find(',', p3 + 1);
        if (line.substr(0, p1) == "\"Record Length\"") {
            int nsamples = std::stoi(line.substr(p1 + 1));
            wf.voltages.reserve(nsamples);
            wf.times.reserve(nsamples);
        }
        if (line.substr(0, p1) == "\"Sample Interval\"") {
            wf.time_period = std::stod(line.substr(p1 + 1, p2 - p1 + 1));
        }
        if (line.substr(0, p1) == "\"Trigger Point\"") {//wf.trig_point = std::stoi(line.substr(p1 + 1, p2 - p1 + 1));
            ;
        }
        if (line.substr(0, p1) == "\"Trigger Time\"") {
            wf.trig_time = std::stod(line.substr(p1 + 1, p2 - p1 + 1));
        }
        if (line.substr(0, p1) == "\"Horizontal Offset\"") {
            wf.time_offset = std::stod(line.substr(p1 + 1, p2 - p1 + 1));
        }
    }
    inputFile.seekg(0); //После предыд.цикла будет читаться строка 7. Это перенесет чтение в 1 строку
    while (getline(inputFile, line)) {
        if (line.find(",,,") != std::string::npos || line.find("\"Record Length\"") != std::string::npos
            || line.find("\"Sample Interval\"") != std::string::npos || line.find("\"Trigger Point\"") != std::string::npos ||
            line.find("\"Trigger Time\"") != std::string::npos ||
            line.find("\"Horizontal Offset\"") != std::string::npos) {   //Поправить (,,,)
            size_t p1 = line.find(',');
            size_t p2 = line.find(',', p1 + 1);
            size_t p3 = line.find(',', p2 + 1);
            size_t p4 = line.find(',', p3 + 1);

            time = stod(line.substr(p3 + 1, p4 - p3 + 1));
            voltage = stod(line.substr(p4 + 1, 10));
            wf.times.push_back(time);
            wf.voltages.push_back(voltage);
        }
    }
    return wf;
}


waveform generate_waveform(double baseline, double noise, double signal) {    //signal = amplitude
    waveform wf;
    const unsigned nsamples = 20000;
    wf.voltages.reserve(nsamples); // Везде сделать так
    wf.times.reserve(nsamples);
    const double time_period = 25.e-12 * 1.e9;
    wf.time_period = time_period;
    const double time_offset = -100e-9 * 1.e9;
    wf.time_offset = time_offset;
    //double cyclevoltage = 0;
    //double cyclevoltage1 = 0;
    const double width = 10e-9 * 1.e9; //))))) ебанина, просто 10, я бухой был, хз
    wf.trig_time = width;
    for (int j = 0; j < nsamples; j++) {
        double time = wf.sample2time(j);
        wf.times.push_back(time);  //sample2time вызызвать здесь

        //double normal = generate_Normal_Double(baseline, noise); //без смещения = noiseV
        double normal = gRandom->Gaus(0, noise);  //noise //const    шум
        double pulse = std::min((signal / width) * fabs(time - width) - signal, 0.);
        //double distortion = time >= 0. ? -6.25e-8*(j - nsamples/5) : 0. ;
        wf.voltages.push_back(pulse + normal + baseline/*+distortion*/); //(voltage_ + noiseV + baseline)
        //cout << voltageData[j] << endl;
    }
    return wf;
}
//моделирование вейвформы для проверок



pulse measure_pulse(const waveform& wf, double baseline, double noise, int pulse_pos) //делает из структуры waveform структуру pulse
{
    pulse pls;
    pls.baseline = baseline;
    pls.noise = noise;
    //cout << pls.baseline << endl;
    //cout << pls.noise << endl;
    _cmp_1_threshold = baseline;
    //cout << _cmp_1_threshold << endl;
    //_cmp_2_threshold = baseline - 4. * pls.noise;  //надо
    //int pulse_pos = wf.find(0, -1, cmp_2);  //надо
    double t3 = wf.sample2time(wf.find(pulse_pos, 0, cmp_1)); //надо
    double t4 = wf.sample2time(wf.find(pulse_pos, -1, cmp_1)); //надо


    int _peak_pos = wf.min_pos(wf.time2sample(t3), wf.time2sample(t4));

    pls.amplitude = wf.voltages[_peak_pos] - baseline;  // pulse_pos = _peak_pos

    pls.area = wf.time_period * wf.sum(wf.time2sample(t3), wf.time2sample(t4)) - baseline * (t4 - t3);
    //cout << pls.amplitude << "    " << pls.area << endl;
    //D(x) = sum(x- <x>)^2/(n-1)
    //D(2x) = 4*D(x)

    // A = A1 - A2
    // A1 = dt * sum(V)
    // A2 = (t4-t3) * sum'(V)*dt/(t2-t1)

    //D(A1) = dt^2*D(sum) = dt^2*sum(D(V)) = dt^2* D(V) * ((t4-t3)/dt) = dt*D(V)*(t4-t3)
    //D(A2) = (t4-t3)^2 * D(sum'(V)*dt/(t2-t1)) = (t4-t3)^2 * (dt/(t2-t1))^2 * D(sum'(V)) = (t4-t3)^2 * dt/(t2-t1) * D(V)
    //
    //D(A) = D(A1) + D(A2) = D(V)dt*(t4-t3)*(1 + (t4-t3)/(t2-t1))
    // D(A) = D(V) * 7.3e-19 = 7.3e-19 * (1e-3)^2 = 7.3e-25(V^2*s^2)
    // <A> = 1e-8 * 2e-2 = 2e-10 (S*V)
    // sigma(A)/ <A> = 0.43%
    //experimental'no = 0.37%

    pls.left = wf.sample2time(wf.find(_peak_pos, wf.time2sample(t3), cmp_1));

    pls.right = wf.sample2time(wf.find(_peak_pos, wf.time2sample(t4), cmp_1));

    pls.peak = wf.sample2time(_peak_pos);

    _cmp_1_threshold = pls.amplitude / 2. + baseline;

    pls.width = wf.sample2time(wf.find(_peak_pos, wf.time2sample(t4), cmp_1)) - wf.sample2time(wf.find(_peak_pos, wf.time2sample(t3), cmp_1));

    pls.peak_volt = wf.voltages[_peak_pos];

    //friend ostream& operator<<(ostream & os, const pulse & pls);
    return pls;
}


void draw_waveform(const waveform& wf, const pulse& pls/* = nullptr*/, TVirtualPad* pad = gPad)//разберемся позже
{
    //TCanvas* canvas = new TCanvas("mainCanvas", "Voltage vs. Time", 800, 600);
    pad->cd();

    double tl = pls.left - 20e-9;
    double tr = pls.right + 20e-9;//e-9
    int left_sample = wf.time2sample(tl);
    int right_sample = wf.time2sample(tr);

    //TGraph* graph = new TGraph(wf.nsamples(), &wf.times[0], &wf.voltages[0]);
    vector <double> voltages1, times1;
    for (int i = 0; i <= right_sample; i++) {
        times1.push_back(1.e6 * wf.times[i]);
        voltages1.push_back(1.e3 * wf.voltages[i]);

    }
    TGraph* graph = new TGraph(right_sample - left_sample, &times1[left_sample], &voltages1[left_sample]);

    graph->SetMarkerStyle(6);
    graph->SetTitle("Voltage vs. Time");
    graph->GetXaxis()->SetTitle("Time, #mus");
    graph->GetYaxis()->SetTitle("Voltage, mV");
    graph->Draw("AP");


    TLatex latex;

    latex.SetTextSize(0.03);
    latex.SetTextColor(kBlack);
    latex.SetTextAlign(31);

    /*latex.DrawLatexNDC(0.95, 0.98, Form("FWHM is %.3f ns", pls.width * 1e9));
    latex.DrawLatexNDC(0.95, 0.95, Form("Peak is at %.3f mV", wf.voltages[wf.min_pos(0, -1)] * 1e3));
    latex.DrawLatexNDC(0.95, 0.92, Form("Peak at %.3f ns", pls.peak * 1e9));

    latex.DrawLatexNDC(0.95, 0.87, Form("integral of the impulse = %.3f nV*s", pls.area * 1e9));
    latex.DrawLatexNDC(0.95, 0.84, Form("start of the signal = %.3f, ns", pls.left * 1e9));//bilo kkk
    latex.DrawLatexNDC(0.95, 0.81, Form("impulse amplitude = %.3f mV", pls.amplitude * 1e3));
    latex.DrawLatexNDC(0.95, 0.78, Form("noise = %.3f mV", pls.noise * 1e3));
    */
    TLine* line1 = new TLine(times1[left_sample], 1.e3 * pls.baseline, times1[right_sample], 1.e3 * pls.baseline);
    TLine* line2 = new TLine(1.e6 * pls.left, 1.e3 * wf.voltages[wf.max_pos(left_sample, right_sample)], 1.e6 * pls.left, 1.e3 * wf.voltages[wf.min_pos(left_sample, right_sample)]);

    TLine* line3 = new TLine(1.e6 * pls.right, 1.e3 * wf.voltages[wf.max_pos(left_sample, right_sample)], 1.e6 * pls.right, 1.e3 * wf.voltages[wf.min_pos(left_sample, right_sample)]);

    line1->Draw();
    line2->Draw();
    line3->Draw();
}
void draw_event(int wf_num, int pulse_num) {
    TCanvas* canvas = new TCanvas("mainCanvas", "Voltage vs. Time", 800, 600);
    waveform wf1;
    switch (wf_num - 1) {
    case 0:
        wf1 = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00000.txt");
        break;
    case 1:
        wf1 = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00001.txt");
        break;
    case 2:
        wf1 = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00002.txt");
        break;
    case 3:
        wf1 = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00003.txt");
        break;
    case 4:
        wf1 = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00004.txt");
        break;
    case 5:
        wf1 = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00005.txt");
        break;
    case 6:
        wf1 = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00006.txt");
        break;
    case 7:
        wf1 = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00007.txt");
        break;
    case 8:
        wf1 = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00008.txt");
        break;
    case 9:
        wf1 = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00009.txt");
        break;
    }
    auto file = new TFile("C:/root_v6.28.04/cal.root");
    TTree* T;
    gDirectory->GetObject("T", T);
    //T->Show(0);

    int waveform_number;
    int Pulse_number, l;
    double area, width, amplitude, t_left, t_right, peak, baseline, noise;

    T->SetBranchAddress("waveform_number", &waveform_number);
    T->SetBranchAddress("Pulse_number", &Pulse_number);
    T->SetBranchAddress("area", &area);
    T->SetBranchAddress("width", &width);
    T->SetBranchAddress("amplitude", &amplitude);
    T->SetBranchAddress("t_left", &t_left);
    T->SetBranchAddress("t_right", &t_right);
    T->SetBranchAddress("peak", &peak);
    T->SetBranchAddress("baseline", &baseline);

    T->SetBranchAddress("noise", &noise);
    Long64_t nentries = T->GetEntries();

    bool found = false;
    for (Long64_t i = 0; i < nentries; i++) {
        T->GetEntry(i);
        if (waveform_number == wf_num && Pulse_number == pulse_num) {
            found = true;
            T->Show(i);
            break;
        }
    }

    pulse pls;
    pulse pls1;
    if (found) {
        pls.area = area;
        pls.width = width;
        pls.amplitude = amplitude;
        pls.left = t_left;
        pls.right = t_right;
        pls.peak = peak;
        pls.baseline = baseline;
        draw_waveform(wf1, pls);
        //pls1 = measure_pulse(wf1, baseline, noise, wf1.time2sample(t_left) + 10);
       // draw_waveform(wf1, pls1);
    }
    else {
        cout << "EVENT NOT FOUND!!! TRY AGAIN" << endl;
    }
}
//передавать сюда waveform_number и Pulse_number. Строить пульсы
//сравнить на глаз и если разницы нет, может их не надо убирать??(насколько далеко отрезатьd)
//1- 1-276
/*2- 277-525
*/


double width_ = 0.;
double amplitude_ = 0.;
double area_ = 0.;
int pulse_numb = 1;
double t_left = 0.;
double t_right = 0.;
double peak_ = 0.;
double baseline = 0.;
double noise = 0.;
double pv = 0.;

void find_pulses(const waveform& wf, double noise_coeff, TTree* tree, int wave_n) {
    //cout << "entered" << endl;
    //int wave_n = 1;
    //cout << wave_n << endl;


    //const double t1 = -90.e-9; // (t1,t2) - baseline region
    //const double t2 = -5.e-9;
    //для SE файлов

    //для SPE
    const double t1 = 0.01e-3; // (t1,t2) - baseline region
    const double t2 = 0.015e-3;

    //cout << "baseline" << endl;
    baseline = wf.sum(wf.time2sample(t1), wf.time2sample(t2)) / (wf.time2sample(t2) - wf.time2sample(t1));
    double disp = 0.;
    //cout << "disp" << endl;
    for (int i = wf.time2sample(t1); i < wf.time2sample(t2); i++) {
        double diff = (wf.voltages[i] - baseline);
        disp += diff * diff;
    }
    disp = disp / (wf.time2sample(t2) - wf.time2sample(t1) - 1);
    //cout << "noise" << endl;
    noise = sqrt(disp);


    int j = 0;
    int i = 0;
    pulse_numb = 1;
    //cout << "cycle" << endl;
    while (j < wf.nsamples() && j >= 0) {
        //_cmp_1_threshold = baseline;
        _cmp_2_threshold = baseline - noise_coeff * noise;  //надо
        int pulse_pos = wf.find(j, -1, cmp_2);  //надо

        if (pulse_pos == wf.nsamples()) {
            break;
        }

        auto pls = measure_pulse(wf, baseline, noise, pulse_pos);
        t_left = pls.left;
        t_right = pls.right;
        width_ = pls.width;
        area_ = pls.area;
        amplitude_ = pls.amplitude;
        peak_ = pls.peak;
        pv = pls.right - pls.left;
        if (tree) {
            tree->Fill();
        }
        cout << j << endl;

        j = wf.time2sample(pls.right) + 3;// + 10 фиксит все, было 1 или 0  // при +3 работает норм, при +2 уже ломается на сотне, при 0 и 1 на первом
        cout << pls << endl;
        pulse_numb++;
    }
    //cout << "finished" << endl;
    //cout << pulse_numb << endl;
    //wave_n++;
}

int wave_n = 0;
void artem_pulse(TTree* tree, const char* file_name)
{
    //auto wv = read_waveform(name);

    //auto wf = generate_waveform(-0.004, 2.e-6, 0.020);
    wave_n++;
    //TCanvas* canvas = new TCanvas("mainCanvas", "Voltage vs. Time", 800, 600);
    auto wf = read_waveform(file_name);
    find_pulses(wf, 4., tree, wave_n);
    //draw_waveform(wf, pls, gPad);
}

void plotHistogram(int a, TTree* tree) {
    TH1F* hist = new TH1F("hist", "amplitudes", 10, -0.03, 0.);

    for (int i = 0; i < a; i++) {
        tree->GetEntry(i);

        hist->Fill(amplitude_);
    }
    TCanvas* canvas = new TCanvas("canvas", "Histogram from TTree", 800, 600);
    hist->Draw();
}
/*
void a(int entries) {

    TFile file("output.root", "RECREATE");
    TTree* tree = new TTree("T", "Pulses");

    tree->Branch("width", &width_, "width/D");
    tree->Branch("area", &area_, "area/D");
    tree->Branch("amplitude", &amplitude_, "amplitude/D");
    //tree->Branch("Event_number", &N);//Еще брэнч для номера импульса 12, 1, 123, итд
    tree->Branch("waveform_number", &wave_n);
    tree->Branch("Pulse_number", &pulse_numb);
    tree->Branch("t_left", &t_left);
    tree->Branch("t_right", &t_right);
    tree->Branch("baseline", &baseline);
    tree->Branch("noise", &noise);
    tree->Branch("peak", &peak_);

    gRandom->SetSeed(74);
    for (int i = 0; i < entries; i++) {
        artem_pulse(tree);
        tree->Show(i);
    }

    int a = tree->GetEntries();
    tree->Write();
    file.Close();
    //plotHistogram(a, tree);
}*/

void read_waveforms() {
    //TFile file("outpuе12345.root", "RECREATE"); file fith SPE
    std::unique_ptr<TFile> file(TFile::Open("fileX1.root", "RECREATE"));

    TTree* tree = new TTree("T", "Pulses");

    tree->Branch("width", &width_, "width/D");
    tree->Branch("area", &area_, "area/D");
    tree->Branch("amplitude", &amplitude_, "amplitude/D");
    //tree->Branch("Event_number", &N);//Еще брэнч для номера импульса 12, 1, 123, итд
    tree->Branch("waveform_number", &wave_n);
    tree->Branch("Pulse_number", &pulse_numb);
    tree->Branch("t_left", &t_left);
    tree->Branch("t_right", &t_right);
    tree->Branch("baseline", &baseline);
    tree->Branch("noise", &noise);
    tree->Branch("peak", &peak_);
    tree->Branch("peak_voltage", &pv);
    //TSystemDirectory dir(".", "C:/root_v6.28.04/runs2");
    //dir.GetListOfFiles()->Print();
    //
    TSystemDirectory dir(".", "runs2");

    for (TObject* name : *dir.GetListOfFiles()) {
        if (name->IsA() == TSystemFile::Class()) {
            //name->Print();
            if (strncmp(name->GetName(), "C1-spe_led-", 11) == 0) {
                auto str = name->GetName();
                artem_pulse(tree, TString::Format("%s/%s", "runs2", str));
                //tree->Fill();ч
            }
        }
    }
    int a = tree->GetEntries();
    tree->Write();
    file->Close();
}

void n() {
    auto wf = read_waveform("C:/root_v6.28.04/runs2/C1-spe_led-00000.txt");
    find_pulses(wf, 4., 0, 348);
}



void n1() {
    auto wf = generate_waveform(-4., 2., -20.);
    pulse pls;
    draw_waveform(wf, pls);
}


TCut cuts() {
    TCut a = "area<-0.03e-9 && amplitude<-0.004 && width>3.55e-9 && width<11.16e-9";
    TCut b = "(t_right - t_left)>0.01e-6 && (t_right - t_left)<0.03e-6 && peak-t_left<12.e-9";
    return a && b;
}

/*
*
*
void getdir(string dir, vector<string>& files)
{
    DIR* dp;
    struct dirent* dirp;
    if ((dp = opendir(dir.c_str())) == NULL) {
        cout << "Error(" << errno << ") opening " << dir << endl;
        return errno;
    }

    while ((dirp = readdir(dp)) != NULL) {
        files.push_back(string(dirp->d_name));
    }
    closedir(dp);
}

int main()
{
    string dir = string(".");
    vector<string> files = vector<string>();

    getdir(dir, files);

    for (unsigned int i = 0; i < files.size(); i++) {
        cout << files[i] << endl;
    }
    return 0;
}*/