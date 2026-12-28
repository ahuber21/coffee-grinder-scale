#pragma once

#include <atomic>
#include <cstdint>

/**
 * Decides atomically whether a network dose request can be accepted. Dosing
 * task opens and closes it with its state; Network task claims it before
 * answering, and a claimed gate cannot be closed, so an accepted request
 * cannot be overtaken by another way of leaving the idle states.
 */
class DoseGate {
 public:
  /** Reserves the grinder for one request; false if it is busy or already reserved. */
  bool claim() { return move(State::OPEN, State::CLAIMED); }

  /** Gives up a claim whose request never reached Dosing task. */
  void release() { move(State::CLAIMED, State::OPEN); }

  /** True while an accepted request has not been taken up yet. */
  bool claimed() const { return state_.load() == State::CLAIMED; }

  /** Admits requests again; leaves a pending claim in place. */
  void open() { move(State::CLOSED, State::OPEN); }

  /** Refuses further requests; false if an accepted one is pending. */
  bool close() { return move(State::OPEN, State::CLOSED) || state_.load() == State::CLOSED; }

  /** Ends a claim once Dosing task has taken up its request. */
  void consume() { state_.store(State::CLOSED); }

 private:
  enum class State : uint8_t { CLOSED, OPEN, CLAIMED };

  bool move(State from, State to) { return state_.compare_exchange_strong(from, to); }

  std::atomic<State> state_{State::CLOSED};  ///< Closed until Dosing task first reaches IDLE.
};
