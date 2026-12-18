#pragma once
#include <deque>
#include <cstddef>

namespace systrace {

// Rolling-window latency anomaly detector.
// Keeps the last `window` latencies; a new sample is anomalous when it
// exceeds mean + kSigma * stddev of the window (checked before insertion),
// once at least `minSamples` samples have been seen. A zero-variance window
// flags any sample strictly greater than the mean by `minJumpMs`.
class RollingAnomalyDetector {
public:
    RollingAnomalyDetector(std::size_t window = 100, double kSigma = 3.0,
                           std::size_t minSamples = 20, double minJumpMs = 50.0);
    // Returns true if `latencyMs` is anomalous vs. the current window.
    bool observe(double latencyMs);
    std::size_t windowSize() const { return window_.size(); }
    double windowMean() const;
private:
    std::size_t windowCap_;
    double kSigma_;
    std::size_t minSamples_;
    double minJumpMs_;
    std::deque<double> window_;
    double sum_ = 0.0;
    double sumSq_ = 0.0;
};

} // namespace systrace
