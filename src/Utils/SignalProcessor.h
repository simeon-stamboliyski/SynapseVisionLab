#pragma once
#include <fftw3.h>
#include <Eigen/Dense>
#include <iir/Butterworth.h>
#include <QVector>
#include <QDebug>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <vector>
#include <complex>
#include <memory>

namespace SignalProcessor {

// ================== BASIC OPERATIONS ==================

inline void applyGain(QVector<double> &data, double gain) {
    if (data.isEmpty()) return;
    for (auto &val : data) val *= gain;
}

inline void applyOffset(QVector<double> &data, double offset) {
    if (data.isEmpty()) return;
    for (auto &val : data) val += offset;
}

inline void normalize(QVector<double> &data, double minVal = 0.0, double maxVal = 1.0) {
    if (data.isEmpty()) return;
    
    auto minMax = std::minmax_element(data.begin(), data.end());
    double currentMin = *minMax.first;
    double currentMax = *minMax.second;
    double range = currentMax - currentMin;
    
    if (range > 0) {
        double targetRange = maxVal - minVal;
        for (auto &val : data) {
            val = minVal + ((val - currentMin) / range) * targetRange;
        }
    }
}

// ================== PROFESSIONAL BANDPASS FILTER ==================

class BandpassFilter {
private:
    Iir::Butterworth::BandPass<4> filter;
    double lastSamplingRate;
    double lastLowCut;
    double lastHighCut;
    
public:
    BandpassFilter() : lastSamplingRate(0), lastLowCut(0), lastHighCut(0) {}
    
    void design(double lowCut, double highCut, double fs) {
        if (fs == lastSamplingRate && lowCut == lastLowCut && highCut == lastHighCut) {
            return;
        }
        
        filter.setup(fs, (lowCut + highCut) / 2.0, highCut - lowCut);
        
        lastSamplingRate = fs;
        lastLowCut = lowCut;
        lastHighCut = highCut;
    }
    
    void apply(QVector<double> &data) {
        filter.reset();
        for (auto &sample : data) {
            sample = filter.filter(sample);
        }
    }
    
    void applyZeroPhase(QVector<double> &data) {
        apply(data);
        std::reverse(data.begin(), data.end());
        apply(data);
        std::reverse(data.begin(), data.end());
    }
};

// Global instance
inline BandpassFilter gBandpassFilter;

// Standalone function
inline void bandpassFilter(QVector<double> &data, double samplingRate, 
                          double lowCutHz, double highCutHz) {
    if (data.isEmpty() || samplingRate <= 0) return;
    if (lowCutHz <= 0 || highCutHz <= lowCutHz || highCutHz >= samplingRate / 2) {
        qWarning() << "Invalid bandpass frequencies";
        return;
    }
    
    gBandpassFilter.design(lowCutHz, highCutHz, samplingRate);
    gBandpassFilter.applyZeroPhase(data);
}

// ================== NOTCH FILTER ==================

inline void notchFilter(QVector<double> &data, double samplingRate, double notchFreq = 50.0) {
    if (data.size() < 4 || samplingRate <= 0) return;
    
    double w0 = 2.0 * M_PI * notchFreq / samplingRate;
    double alpha = std::tan(w0 / (2.0 * 30.0));  // Q = 30, narrow notch
    double b0 = 1.0;
    double b1 = -2.0 * cos(w0);
    double b2 = 1.0;
    double a0 = 1.0 + alpha;
    double a1 = -2.0 * cos(w0);
    double a2 = 1.0 - alpha;
    
    QVector<double> y(data.size());
    if (data.size() >= 2) {
        y[0] = data[0];
        y[1] = data[1];
    }
    
    for (int i = 2; i < data.size(); ++i) {
        y[i] = (b0 * data[i] + b1 * data[i-1] + b2 * data[i-2] 
                - a1 * y[i-1] - a2 * y[i-2]) / a0;
    }
    
    data = y;
}

// ================== STATISTICS ==================

inline double mean(const QVector<double> &data) {
    if (data.isEmpty()) return 0.0;
    return std::accumulate(data.begin(), data.end(), 0.0) / data.size();
}

inline double standardDeviation(const QVector<double> &data) {
    if (data.size() < 2) return 0.0;
    double m = mean(data);
    double variance = 0.0;
    for (double val : data) {
        double diff = val - m;
        variance += diff * diff;
    }
    return std::sqrt(variance / data.size());
}

inline double minValue(const QVector<double> &data) {
    if (data.isEmpty()) return 0.0;
    return *std::min_element(data.begin(), data.end());
}

inline double maxValue(const QVector<double> &data) {
    if (data.isEmpty()) return 0.0;
    return *std::max_element(data.begin(), data.end());
}

// ================== MONTAGES ==================
inline void applyAverageReference(QVector<QVector<double>> &allChannelData) {
    if (allChannelData.isEmpty()) {
        qWarning() << "Average Reference: No data";
        return;
    }
    
    int numSamples = allChannelData[0].size();
    int numChannels = allChannelData.size();
    
    if (numChannels == 0 || numSamples == 0) {
        qWarning() << "Average Reference: Invalid dimensions";
        return;
    }
    
    QVector<double> average(numSamples, 0.0);
    
    // Compute average at each time point
    for (int s = 0; s < numSamples; ++s) {
        double sum = 0.0;
        int validChannels = 0;
        bool hasValidData = false;
        
        for (int ch = 0; ch < numChannels; ++ch) {
            double val = allChannelData[ch][s];
            
            if (std::isfinite(val)) {  // isfinite checks for both NaN and Inf
                sum += val;
                validChannels++;
                hasValidData = true;
            } else {
                // Replace invalid value with 0 to prevent propagation
                allChannelData[ch][s] = 0.0;
            }
        }
        
        if (validChannels > 0 && hasValidData) {
            average[s] = sum / validChannels;
        } else {
            average[s] = 0.0;
        }
        
        // Ensure average itself is valid
        if (!std::isfinite(average[s])) {
            average[s] = 0.0;
        }
    }
    
    // Subtract average from each channel
    for (int ch = 0; ch < numChannels; ++ch) {
        for (int s = 0; s < numSamples; ++s) {
            double original = allChannelData[ch][s];
            double result = original - average[s];
            
            // Check if result is valid
            if (std::isfinite(result)) {
                allChannelData[ch][s] = result;
            } else {
                qDebug() << "NaN detected in channel" << ch << "at sample" << s 
                         << "original:" << original << "avg:" << average[s];
                allChannelData[ch][s] = 0.0;
            }
        }
    }
}

inline int findChannelIndex(const QVector<QString> &labels, const QString &name) {
    for (int i = 0; i < labels.size(); ++i) {
        if (labels[i].trimmed().remove('.').compare(name, Qt::CaseInsensitive) == 0) {
            return i;
        }
    }
    return -1;
}

inline void applyBipolarMontage(QVector<QVector<double>> &allChannelData,
                                QVector<QString> &channelLabels) {
    if (allChannelData.size() < 2) {
        qWarning() << "Bipolar Montage: Need at least 2 channels, have" << allChannelData.size();
        return;
    }
    
    qDebug() << "Generating bipolar pairs from" << channelLabels.size() << "channels";
    
    QVector<QPair<int, int>> pairs;
    
    // Standard longitudinal (double banana) pairs, old names T3/T4/T5/T6 included
    const char *standardPairs[][2] = {
        {"Fp1","F7"},{"F7","T7"},{"T7","P7"},{"P7","O1"},{"F7","T3"},{"T3","T5"},{"T5","O1"},
        {"Fp2","F8"},{"F8","T8"},{"T8","P8"},{"P8","O2"},{"F8","T4"},{"T4","T6"},{"T6","O2"},
        {"Fp1","F3"},{"F3","C3"},{"C3","P3"},{"P3","O1"},{"Fp2","F4"},{"F4","C4"},{"C4","P4"},{"P4","O2"},
        {"Fz","Cz"},{"Cz","Pz"}};
    for (const auto &sp : standardPairs) {
        int a = findChannelIndex(channelLabels, sp[0]);
        int b = findChannelIndex(channelLabels, sp[1]);
        if (a >= 0 && b >= 0) pairs.append({a, b});
    }
    
    if (pairs.isEmpty()) {
        qDebug() << "No pattern-based pairs found, using consecutive channels";
        for (int i = 0; i < channelLabels.size() - 1; ++i) {
            pairs.append({i, i+1});
            qDebug() << "Created consecutive pair:" << channelLabels[i] 
                     << "-" << channelLabels[i+1];
        }
    }
    
    if (pairs.isEmpty()) {
        qWarning() << "Bipolar Montage: Could not create any pairs";
        return;
    }
    
    // Calculate bipolar channels
    QVector<QVector<double>> bipolarData;
    QVector<QString> bipolarLabels;
    int numSamples = allChannelData[0].size();
    
    for (const auto &pair : pairs) {
        int idx1 = pair.first;
        int idx2 = pair.second;
        
        QVector<double> diff(numSamples, 0.0);
        bool hasValidData = false;
        
        for (int j = 0; j < numSamples; ++j) {
            double val1 = allChannelData[idx1][j];
            double val2 = allChannelData[idx2][j];
            
            if (std::isfinite(val1) && std::isfinite(val2)) {
                diff[j] = val1 - val2;
                hasValidData = true;
            } else {
                diff[j] = 0.0;
            }
        }
        
        if (hasValidData) {
            bipolarData.append(diff);
            bipolarLabels.append(channelLabels[idx1].trimmed().remove('.') + "-" + channelLabels[idx2].trimmed().remove('.'));
        }
    }
    
    if (!bipolarData.isEmpty()) {
        allChannelData = bipolarData;
        channelLabels = bipolarLabels;
        qDebug() << "Bipolar montage created" << bipolarData.size() << "channels";
    } else {
        qWarning() << "Bipolar Montage: No valid bipolar data generated";
    }
}

struct ElectrodePos { const char *name; double x, y, z; };

// Standard 10-20 / 10-10 electrode positions in cm (from MNE standard_1020)
inline const ElectrodePos *electrodePosition(const QString &label) {
    static const ElectrodePos table[] = {
        {"FP1",-2.9,8.4,-0.7},{"FPZ",0.0,8.8,-0.2},{"FP2",3.0,8.5,-0.7},{"AF9",-4.9,6.4,-4.8},{"AF7",-5.5,6.9,-1.1},{"AF5",-4.5,7.3,0.6},
        {"AF3",-3.4,7.7,2.1},{"AF1",-1.8,8.0,3.3},{"AFZ",0.0,8.1,3.5},{"AF2",2.0,8.0,3.3},{"AF4",3.6,7.8,2.2},{"AF6",4.7,7.4,0.6},
        {"AF8",5.6,7.0,-1.1},{"AF10",5.0,6.4,-4.8},{"F9",-7.0,4.2,-5.0},{"F7",-7.0,4.2,-1.1},{"F5",-6.4,4.8,1.7},{"F3",-5.0,5.3,4.2},
        {"F1",-2.7,5.7,6.0},{"FZ",0.0,5.9,6.6},{"F2",3.0,5.8,6.0},{"F4",5.2,5.4,4.1},{"F6",6.8,5.0,1.6},{"F8",7.3,4.4,-1.2},
        {"F10",7.2,4.2,-5.0},{"FT9",-8.4,1.5,-5.0},{"FT7",-8.1,1.4,-1.1},{"FC5",-7.7,1.9,2.4},{"FC3",-6.0,2.3,5.6},{"FC1",-3.4,2.6,8.0},
        {"FCZ",0.0,2.7,8.9},{"FC2",3.5,2.6,7.9},{"FC4",6.2,2.4,5.6},{"FC6",8.0,2.0,2.4},{"FT8",8.2,1.5,-1.1},{"FT10",8.4,1.4,-5.1},
        {"T9",-8.6,-1.6,-4.8},{"T7",-8.4,-1.6,-0.9},{"C5",-8.0,-1.4,2.9},{"C3",-6.5,-1.2,6.4},{"C1",-3.6,-1.0,9.0},{"CZ",0.0,-0.9,10.0},
        {"C2",3.8,-1.0,8.8},{"C4",6.7,-1.1,6.4},{"C6",8.3,-1.3,2.9},{"T8",8.5,-1.5,-0.9},{"T10",8.6,-1.6,-4.8},{"TP9",-8.6,-4.7,-4.6},
        {"TP7",-8.5,-4.6,-0.7},{"CP5",-8.0,-4.7,3.1},{"CP3",-6.4,-4.7,6.6},{"CP1",-3.6,-4.7,9.1},{"CPZ",0.0,-4.7,9.9},{"CP2",3.8,-4.7,9.1},
        {"CP4",6.7,-4.7,6.6},{"CP6",8.3,-4.6,3.1},{"TP8",8.6,-4.6,-0.7},{"TP10",8.6,-4.7,-4.6},{"P9",-7.3,-7.4,-4.1},{"P7",-7.2,-7.3,-0.2},
        {"P5",-6.7,-7.6,2.8},{"P3",-5.3,-7.9,5.6},{"P1",-2.9,-8.1,7.5},{"PZ",0.0,-8.1,8.3},{"P2",3.2,-8.0,7.7},{"P4",5.6,-7.9,5.7},
        {"P6",6.8,-7.6,2.8},{"P8",7.3,-7.3,-0.3},{"P10",7.4,-7.4,-4.1},{"PO9",-5.5,-9.8,-3.5},{"PO7",-5.5,-9.8,0.3},{"PO5",-4.8,-9.9,2.2},
        {"PO3",-3.7,-10.1,3.7},{"PO1",-1.9,-10.2,4.7},{"POZ",0.0,-10.2,5.1},{"PO2",2.0,-10.2,4.6},{"PO4",3.7,-10.1,3.6},{"PO6",5.0,-9.9,2.2},
        {"PO8",5.6,-9.8,0.3},{"PO10",5.5,-9.8,-3.6},{"O1",-2.9,-11.2,0.9},{"OZ",0.0,-11.5,1.5},{"O2",3.0,-11.2,0.9},{"O9",-3.0,-11.5,-2.9},
        {"IZ",0.0,-11.9,-2.3},{"O10",3.0,-11.4,-2.9},{"T3",-8.4,-1.6,-0.9},{"T5",-7.2,-7.3,-0.2},{"T4",8.5,-1.5,-0.9},{"T6",7.3,-7.3,-0.3}};
    for (const auto &p : table) {
        if (label.trimmed().remove('.').compare(p.name, Qt::CaseInsensitive) == 0) return &p;
    }
    return nullptr;
}

inline void applyLaplacianMontage(QVector<QVector<double>> &allChannelData,
                                  const QVector<QString> &channelLabels) {
    if (allChannelData.size() < 3) {
        qWarning() << "Laplacian Montage: Need at least 3 channels, have" << allChannelData.size();
        return;
    }
    
    // First, clean the input data
    for (int ch = 0; ch < allChannelData.size(); ++ch) {
        for (int s = 0; s < allChannelData[ch].size(); ++s) {
            if (!std::isfinite(allChannelData[ch][s])) {
                allChannelData[ch][s] = 0.0;
            }
        }
    }
    
    QVector<QVector<double>> laplacianData = allChannelData;
    int numChannels = allChannelData.size();
    int numSamples = allChannelData[0].size();
    int nanCount = 0;
    
    // Neighbors are the 4 closest electrodes on the head (Hjorth Laplacian)
    QVector<QVector<int>> neighbors(numChannels);
    for (int ch = 0; ch < numChannels; ++ch) {
        const ElectrodePos *p = electrodePosition(channelLabels.value(ch));
        if (!p) continue;
        QVector<QPair<double, int>> dist;
        for (int j = 0; j < numChannels; ++j) {
            const ElectrodePos *q = electrodePosition(channelLabels.value(j));
            if (j != ch && q) dist.append({std::pow(p->x - q->x, 2) + std::pow(p->y - q->y, 2) + std::pow(p->z - q->z, 2), j});
        }
        std::sort(dist.begin(), dist.end());
        for (int k = 0; k < qMin(4, dist.size()); ++k) neighbors[ch].append(dist[k].second);
    }
    
    for (int s = 0; s < numSamples; ++s) {
        for (int ch = 0; ch < numChannels; ++ch) {
            double neighborSum = 0.0;
            int neighborCount = 0;
            
            for (int nb : neighbors[ch]) {
                double val = allChannelData[nb][s];
                if (std::isfinite(val)) {
                    neighborSum += val;
                    neighborCount++;
                }
            }
            
            double currentVal = allChannelData[ch][s];
            
            if (neighborCount > 0 && std::isfinite(currentVal)) {
                double neighborAvg = neighborSum / neighborCount;
                // Ensure neighborAvg is finite
                if (std::isfinite(neighborAvg)) {
                    laplacianData[ch][s] = currentVal - neighborAvg;
                } else {
                    laplacianData[ch][s] = currentVal;
                    nanCount++;
                }
            } else {
                laplacianData[ch][s] = std::isfinite(currentVal) ? currentVal : 0.0;
            }
            
            // Final safety check
            if (!std::isfinite(laplacianData[ch][s])) {
                laplacianData[ch][s] = 0.0;
                nanCount++;
            }
        }
    }
    
    allChannelData = laplacianData;
    
    if (nanCount > 0) {
        qDebug() << "Laplacian montage applied with" << nanCount << "NaN corrections";
    } else {
        qDebug() << "Laplacian montage applied successfully";
    }
}

enum MontageType {
    MontageBipolar,
    MontageAverageReference,
    MontageLaplacian
};

inline void applyMontage(QVector<QVector<double>> &allChannelData, 
                        QVector<QString> &channelLabels,
                        MontageType montage) {
    if (allChannelData.isEmpty()) {
        qWarning() << "Montage: No data";
        return;
    }

    for (int ch = 0; ch < allChannelData.size(); ++ch) {
        for (int s = 0; s < allChannelData[ch].size(); ++s) {
            if (std::isnan(allChannelData[ch][s])) {
                qDebug() << "NaN found in input - channel" << ch << "sample" << s;
                allChannelData[ch][s] = 0.0; 
            }
        }
    }
    
    qDebug() << "Applying montage type:" << montage;
    
    switch (montage) {
        case MontageAverageReference:
            applyAverageReference(allChannelData);
            break;
        case MontageBipolar:
            applyBipolarMontage(allChannelData, channelLabels);
            break;
        case MontageLaplacian:
            applyLaplacianMontage(allChannelData, channelLabels);
            break;
        default:
            qWarning() << "Unknown montage type";
            return;
    }
    
    // Final validation
    if (!allChannelData.isEmpty()) {
        qDebug() << "Montage complete. Channels:" << allChannelData.size() 
                 << "Samples:" << allChannelData[0].size();
    }
}

// ================== FREQUENCY ANALYSIS ==================

inline QVector<double> powerSpectrum(const QVector<double> &data, double samplingRate) {
    QVector<double> spectrum;
    if (data.isEmpty() || samplingRate <= 0) return spectrum;
    
    int N = data.size();
    spectrum.resize(N/2 + 1);
    
    fftw_complex *in = (fftw_complex*) fftw_malloc(sizeof(fftw_complex) * N);
    fftw_complex *out = (fftw_complex*) fftw_malloc(sizeof(fftw_complex) * N);
    
    for (int i = 0; i < N; ++i) {
        in[i][0] = data[i];
        in[i][1] = 0.0;
    }
    
    fftw_plan p = fftw_plan_dft_1d(N, in, out, FFTW_FORWARD, FFTW_ESTIMATE);
    fftw_execute(p);
    
    for (int i = 0; i <= N/2; ++i) {
        double real = out[i][0];
        double imag = out[i][1];
        // one-sided: double every bin except 0 Hz and Nyquist
        double side = (i == 0 || 2 * i == N) ? 1.0 : 2.0;
        spectrum[i] = side * std::sqrt(real*real + imag*imag) / N;
    }
    
    fftw_destroy_plan(p);
    fftw_free(in);
    fftw_free(out);
    
    return spectrum;
}

struct BandPower {
    double delta;    // 0.5-4 Hz
    double theta;    // 4-8 Hz  
    double alpha;    // 8-13 Hz
    double beta;     // 13-30 Hz
    double gamma;    // 30-100 Hz
};

inline BandPower calculateBandPower(const QVector<double> &data, double samplingRate) {
    BandPower power = {0.0, 0.0, 0.0, 0.0, 0.0};
    
    auto spectrum = powerSpectrum(data, samplingRate);
    if (spectrum.isEmpty()) return power;
    
    double freqResolution = samplingRate / data.size();
    
    for (int i = 0; i < spectrum.size(); ++i) {
        double freq = i * freqResolution;
        double p = spectrum[i] * spectrum[i] / 2.0;
        
        if (freq >= 0.5 && freq < 4.0) power.delta += p;
        else if (freq >= 4.0 && freq < 8.0) power.theta += p;
        else if (freq >= 8.0 && freq < 13.0) power.alpha += p;
        else if (freq >= 13.0 && freq < 30.0) power.beta += p;
        else if (freq >= 30.0 && freq < 100.0) power.gamma += p;
    }
    
    return power;
}

inline void removeDC(QVector<double> &data) {
    if (data.isEmpty()) return;
    double mean = std::accumulate(data.begin(), data.end(), 0.0) / data.size();
    for (auto &val : data) val -= mean;
}

inline QVector<double> extractTimeWindow(const QVector<double> &data, 
                                        double samplingRate,
                                        double startTime, double duration) {
    QVector<double> result;
    if (data.isEmpty() || samplingRate <= 0) return result;
    
    int startSample = static_cast<int>(startTime * samplingRate);
    int endSample = static_cast<int>((startTime + duration) * samplingRate);
    
    startSample = std::max(0, startSample);
    endSample = std::min(data.size() - 1, endSample);
    
    if (startSample <= endSample) {
        result.reserve(endSample - startSample + 1);
        for (int i = startSample; i <= endSample; ++i) {
            result.append(data[i]);
        }
    }
    return result;
}

}