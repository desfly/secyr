#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace hg::boiler {

// Pure, dry-run policy: never touches GPIO, existing outputs or the network.
enum class Mode : uint8_t { Off, Auto, Manual };
enum class Selector : uint8_t { Unknown, Off, Auto, Manual };
enum class Reason : uint8_t {
    Off, Day, Night, Manual, ClockUnknown, GridUnsafe, BudgetUnsafe,
    ThermalUnsafe, FeedbackUnknown, FeedbackMismatch, SelectorUnknown
};
enum class Ack : uint8_t { Accepted, Unauthorized, Invalid, Stale, PersistFailed };
struct Input {
    uint64_t monotonic_ms{};
    bool clock_valid{};
    uint16_t kyiv_minute{}; // 0..1439, derived from commissioned UTC RTC
    bool grid_present_confirmed{};
    bool budget_safe_confirmed{};
    bool thermal_safe_confirmed{};
    bool feedback_known{};
    bool feedback_on{};
    Selector selector{Selector::Unknown};
};
struct Decision { bool demand{}; Reason reason{Reason::Off}; };
struct Command {
    uint64_t boot_nonce{}; // fresh random nonce for every boot
    uint64_t sequence{}; // shared across Ethernet and BLE
    uint64_t expires_ms{}; // controller monotonic domain, never wall clock
    Mode mode{Mode::Off};
    uint16_t manual_minutes{};
};
struct Event { uint64_t id{}, monotonic_ms{}; Decision decision{}; };
using Persist = bool (*)(Mode, void*);

constexpr bool night(uint16_t minute) {
    return minute < 420 || (minute >= 1380 && minute < 1440);
}

class Controller {
public:
    explicit Controller(uint64_t boot_nonce, Mode restored = Mode::Off)
        : nonce_(boot_nonce), saved_(restored == Mode::Auto ? Mode::Auto : Mode::Off) {}

    // Call from a single owner task. authenticated means an already verified
    // operator, not simply a connected LAN/BLE peer. Commands are dry-run.
    Ack command(const Command& c, bool authenticated, uint64_t now, Persist persist, void* ctx) {
        if (!authenticated) return Ack::Unauthorized;
        if (!nonce_ || c.boot_nonce != nonce_ || !c.sequence || c.sequence <= sequence_ ||
            c.expires_ms <= now || c.expires_ms - now > 10000) return Ack::Stale;
        if (c.mode == Mode::Manual) {
            if (c.manual_minutes != 30 && c.manual_minutes != 60 && c.manual_minutes != 120)
                return Ack::Invalid;
            if (now > std::numeric_limits<uint64_t>::max() - uint64_t(c.manual_minutes)*60000)
                return Ack::Invalid;
            manual_until_ = now + uint64_t(c.manual_minutes)*60000;
        } else if (c.mode == Mode::Auto || c.mode == Mode::Off) {
            if (c.manual_minutes) return Ack::Invalid;
            if (c.mode != saved_ && (!persist || !persist(c.mode, ctx))) return Ack::PersistFailed;
            saved_ = c.mode;
            manual_until_ = 0;
        } else return Ack::Invalid;
        sequence_ = c.sequence;
        return Ack::Accepted; // accepted policy, NOT relay/contact confirmation
    }

    Decision tick(const Input& in) {
        // Physical OFF cancels a remote manual lease; returning to AUTO
        // must not resurrect a previously cancelled manual command.
        if (in.selector == Selector::Off) manual_until_ = 0;
        if (seen_ && in.monotonic_ms < last_ms_) {
            manual_until_ = 0;
            latched_ = true;
        }
        if (seen_ && in.monotonic_ms >= last_ms_ &&
            in.monotonic_ms - changed_ms_ >= 3000 && in.feedback_known &&
            in.feedback_on != last_.demand) latched_ = true;
        auto d = evaluate(in);
        // An unexpected energized contactor when no demand exists is latched.
        // Allow the same bounded transition time for normal switch-off.
        if (!seen_ && in.feedback_known && in.feedback_on) {
            latched_ = true;
            d = {false, Reason::FeedbackMismatch};
        }
        if (!seen_ || d.demand != last_.demand) changed_ms_ = in.monotonic_ms;
        if (!seen_ || d.demand != last_.demand || d.reason != last_.reason) {
            if (count_ == events_.size()) ++dropped_;
            else ++count_;
            events_[head_] = {++event_id_, in.monotonic_ms, d};
            head_ = (head_ + 1) % events_.size();
        }
        seen_ = true;
        last_ = d;
        last_ms_ = in.monotonic_ms;
        return d;
    }

    Mode saved_mode() const { return saved_; }
    uint64_t accepted_sequence() const { return sequence_; }
    uint64_t dropped_events() const { return dropped_; }
    std::size_t event_count() const { return count_; }
    Event event(std::size_t index) const {
        if (index >= count_) return {};
        return events_[(head_ + events_.size() - count_ + index) % events_.size()];
    }

private:
    Decision evaluate(const Input& in) const {
        if (latched_) return {false, Reason::FeedbackMismatch};
        if (in.selector != Selector::Off && in.selector != Selector::Auto && in.selector != Selector::Manual) return {false, Reason::SelectorUnknown};
        if (!in.feedback_known) return {false, Reason::FeedbackUnknown};
        if (!in.grid_present_confirmed) return {false, Reason::GridUnsafe};
        if (!in.budget_safe_confirmed) return {false, Reason::BudgetUnsafe};
        if (!in.thermal_safe_confirmed) return {false, Reason::ThermalUnsafe};
        if (in.selector == Selector::Off) return {false, Reason::Off};
        if (in.selector == Selector::Manual || (manual_until_ && in.monotonic_ms < manual_until_))
            return {true, Reason::Manual};
        if (saved_ != Mode::Auto) return {false, Reason::Off};
        if (!in.clock_valid || in.kyiv_minute >= 1440) return {false, Reason::ClockUnknown};
        return night(in.kyiv_minute) ? Decision{true, Reason::Night} : Decision{false, Reason::Day};
    }

    uint64_t nonce_{}, sequence_{}, manual_until_{}, last_ms_{}, changed_ms_{};
    Mode saved_{Mode::Off};
    bool seen_{}, latched_{};
    Decision last_{};
    std::array<Event, 64> events_{};
    std::size_t head_{}, count_{};
    uint64_t event_id_{}, dropped_{};
};
} // namespace hg::boiler
