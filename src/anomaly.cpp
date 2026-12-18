#include "systrace/anomaly.hpp"
#include <cmath>

namespace systrace {

RollingAnomalyDetector::RollingAnomalyDetector(std::size_t window, double kSigma,
                                               std::size_t minSamples, double minJumpMs)
    : windowCap_(window ? window : 1), kSigma_(kSigma),
      minSamples_(minSamples), minJumpMs_(minJumpMs) {}

double RollingAnomalyDetector::windowMean() const {
    if (window_.empty()) return 0.0;
    return sum_ / static_cast<double>(window_.size());
}

bool RollingAnomalyDetector::observe(double latencyMs) {
    bool anomalous = false;
    if (window_.size() >= minSamples_) {
        double n = static_cast<double>(window_.size());
        double mean = sum_ / n;
        double var = sumSq_ / n - mean * mean;
        if (var < 0) var = 0; // floating-point guard
        double sd = std::sqrt(var);
        if (sd == 0.0) {
            anomalous = latencyMs > mean + minJumpMs_;
        } else {
            anomalous = latencyMs > mean + kSigma_ * sd &&
                        latencyMs > mean + minJumpMs_;
        }
    }
    window_.push_back(latencyMs);
    sum_ += latencyMs;
    sumSq_ += latencyMs * latencyMs;
    if (window_.size() > windowCap_) {
        double old = window_.front();
        window_.pop_front();
        sum_ -= old;
        sumSq_ -= old * old;
    }
    return anomalous;
}

} // namespace systrace
