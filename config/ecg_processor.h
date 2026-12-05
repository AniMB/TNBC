#pragma once
#include "patient_session.h"

namespace patient_monitor {

class IRPeakDetector {
public:
    virtual ~IRPeakDetector() = default;

    virtual void reset() = 0;

    virtual bool findRPeak(
        int32_t value,
        uint64_t time_us,
        uint64_t& peak_us
    ) = 0;
};

struct EcgEstimate {
    bool valid = false;
    bool synthetic = false;
    uint16_t bpm = 0;
    uint64_t peak_us = 0;
};

class EcgProcessor {
public:
    EcgProcessor(
        IRPeakDetector* detector = nullptr,
        uint64_t max_sample_gap_us = 0,
        uint64_t max_peak_age_us = 0,
        bool allow_synthetic = false
    );

    EcgEstimate onSample(const EcgFrame& frame);
    EcgEstimate expire(uint64_t now_us);
    void reset();

private:
    IRPeakDetector* detector_;

    uint64_t max_sample_gap_us_;
    uint64_t max_peak_age_us_;

    bool allow_synthetic_;

    bool have_sample_ = false;
    bool have_peak_ = false;

    SampleEnvelope previous_{};

    uint64_t segment_start_us_ = 0;
    uint64_t last_peak_us_ = 0;

    static constexpr unsigned WINDOW = 4;

    uint64_t rr_[WINDOW]{};

    unsigned count_ = 0;
    unsigned next_ = 0;

    EcgEstimate estimate_{};
};

} // namespace patient_monitor
