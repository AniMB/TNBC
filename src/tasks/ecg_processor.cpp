#include "../../include/patient_monitor/ecg_processor.h"
#include <limits>

namespace patient_monitor {

EcgProcessor::EcgProcessor(IRPeakDetector* detector,
                           uint64_t max_sample_gap_us,
                           uint64_t max_peak_age_us,
                           bool allow_synthetic)
    : detector_(detector), max_sample_gap_us_(max_sample_gap_us),
      max_peak_age_us_(max_peak_age_us), allow_synthetic_(allow_synthetic) {}

void EcgProcessor::reset() {
    if (detector_) detector_->reset();
    have_sample_ = have_peak_ = false;
    previous_ = SampleEnvelope{};
    segment_start_us_ = last_peak_us_ = 0;
    count_ = next_ = 0;
    estimate_ = EcgEstimate{};
}

EcgEstimate EcgProcessor::expire(uint64_t now_us) {
    if ((have_sample_ && (now_us < previous_.monotonic_timestamp_us ||
        now_us - previous_.monotonic_timestamp_us > max_sample_gap_us_)) ||
        (have_peak_ && (now_us < last_peak_us_ ||
        now_us - last_peak_us_ > max_peak_age_us_))) {
        reset();
    }
    return estimate_;
}

EcgEstimate EcgProcessor::onSample(const EcgFrame& frame) {
    const auto& e = frame.envelope;
    const auto t = e.monotonic_timestamp_us;
    const bool synthetic = (e.quality_flags & QualityFlags::SYNTHETIC_MOCK) != 0;
    constexpr uint16_t bad = QualityFlags::CLIPPED | QualityFlags::NOISY |
        QualityFlags::LEAD_OFF | QualityFlags::MOTION_ARTIFACT | QualityFlags::OVERRUN_LOSS;
    if (!detector_ || !max_sample_gap_us_ || !max_peak_age_us_ ||
        !e.patient_id || !e.session_id || !(e.quality_flags & QualityFlags::VALID) ||
        (e.quality_flags & bad) || (synthetic && !allow_synthetic_)) {
        reset();
        return estimate_;
    }
    if (have_sample_) {
        const bool new_session = e.patient_id != previous_.patient_id ||
                                 e.session_id != previous_.session_id;
        const bool source_changed = synthetic !=
            ((previous_.quality_flags & QualityFlags::SYNTHETIC_MOCK) != 0);
        if (new_session || source_changed) {
            reset();
        } else if (t <= previous_.monotonic_timestamp_us) {
            reset();
            return estimate_; // duplicate or reversed time: reject this frame
        } else if (e.sequence != static_cast<uint32_t>(previous_.sequence + 1u) ||
                   t - previous_.monotonic_timestamp_us > max_sample_gap_us_ ||
                   (have_peak_ && t - last_peak_us_ > max_peak_age_us_)) {
            reset();
        }
    }
    if (!have_sample_) segment_start_us_ = t;
    previous_ = e;
    have_sample_ = true;
    uint64_t peak_us = 0;
    if (!detector_->findRPeak(frame.channel1_raw, t, peak_us)) return estimate_;
    if (peak_us < segment_start_us_ || peak_us > t ||
        (have_peak_ && peak_us <= last_peak_us_)) {
        reset();
        return estimate_;
    }
    if (have_peak_) {
        rr_[next_] = peak_us - last_peak_us_;
        next_ = (next_ + 1) % WINDOW;
        if (count_ < WINDOW) ++count_;
        if (count_ == WINDOW) {
            double sum = 0;
            for (auto interval : rr_) sum += static_cast<double>(interval);
            const double bpm = 60000000.0 * WINDOW / sum;
            if (bpm >= 0.5 && bpm <= std::numeric_limits<uint16_t>::max()) {
                estimate_.valid = true;
                estimate_.synthetic = synthetic;
                estimate_.bpm = static_cast<uint16_t>(bpm + 0.5);
                estimate_.peak_us = peak_us;
            } else {
                reset();
                return estimate_;
            }
        }
    }
    last_peak_us_ = peak_us;
    have_peak_ = true;
    return estimate_;
}

} // namespace patient_monitor
