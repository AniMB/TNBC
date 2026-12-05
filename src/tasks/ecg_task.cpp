#include "../../include/patient_monitor/ecg_task.h"
#include "../../config/defaults.h"

namespace patient_monitor {

static int32_t decodeSigned24(const uint8_t* data) {
    int32_t value =
        (static_cast<int32_t>(data[0]) << 16) |
        (static_cast<int32_t>(data[1]) << 8) |
         static_cast<int32_t>(data[2]);

    return (value & 0x800000)
        ? value - 0x1000000
        : value;
}

EcgRingBuffer::EcgRingBuffer(size_t capacity)
    : capacity_(capacity > 0 ? capacity : 256),
      head_(0),
      tail_(0),
      overrun_count_(0) {
    buffer_ = new EcgFrame[capacity_]();
}

EcgRingBuffer::~EcgRingBuffer() {
    delete[] buffer_;
}

bool EcgRingBuffer::push(const EcgFrame& frame) {
    size_t next_head = (head_ + 1) % capacity_;
    if (next_head == tail_) {
        overrun_count_++;
        return false;
    }
    buffer_[head_] = frame;
    head_ = next_head;
    return true;
}

bool EcgRingBuffer::pop(EcgFrame& frame) {
    if (head_ == tail_) {
        return false;
    }
    frame = buffer_[tail_];
    tail_ = (tail_ + 1) % capacity_;
    return true;
}

size_t EcgRingBuffer::size() const {
    if (head_ >= tail_) {
        return head_ - tail_;
    }
    return capacity_ - (tail_ - head_);
}

void EcgRingBuffer::reset() {
    head_ = 0;
    tail_ = 0;
    overrun_count_ = 0;
}

EcgTask::EcgTask(ISpiBus& spi_bus, EcgRingBuffer& ring_buffer)
    : spi_bus_(spi_bus),
      ring_buffer_(ring_buffer),
      sequence_(0),
      drdy_signaled_(false) {}

void EcgTask::onDataReady() {
    drdy_signaled_ = true;
}

void EcgTask::step() {
    if (!drdy_signaled_) {
        return;
    }

    drdy_signaled_ = false;

    const uint32_t seq = sequence_++;

    if (!spi_bus_.lock(10)) return;

    uint8_t tx[6] = {0};
    uint8_t rx[6] = {0};

    const bool ok =
        spi_bus_.transfer(0xFF, tx, rx, sizeof(tx));

    spi_bus_.unlock();

    if (!ok) return;

    EcgFrame frame;

    frame.envelope = SampleEnvelope(
        1, 1,
        (1000000ULL / config::MOCK_ECG_SAMPLE_RATE_HZ) * seq,
        seq,
        QualityFlags::VALID | QualityFlags::SYNTHETIC_MOCK
    );

    frame.channel1_raw = decodeSigned24(&rx[0]);
    frame.channel2_raw = decodeSigned24(&rx[3]);
    frame.status_word = 0;

    ring_buffer_.push(frame);
}

void startEcgTask(void* /*pvParameters*/) {
}

} // namespace patient_monitor
