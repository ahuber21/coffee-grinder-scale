#include <unity.h>

#include "DoseGate.h"

void setUp() {}
void tearDown() {}

void test_refuses_until_opened() {
  DoseGate gate;
  TEST_ASSERT_FALSE(gate.claim());
  gate.open();
  TEST_ASSERT_TRUE(gate.claim());
}

void test_only_one_claim_at_a_time() {
  DoseGate gate;
  gate.open();
  TEST_ASSERT_TRUE(gate.claim());
  TEST_ASSERT_FALSE(gate.claim());
}

void test_pending_claim_blocks_close_and_survives_open() {
  DoseGate gate;
  gate.open();
  gate.claim();
  TEST_ASSERT_FALSE(gate.close());
  gate.open();
  TEST_ASSERT_TRUE(gate.claimed());
}

void test_closed_gate_refuses() {
  DoseGate gate;
  gate.open();
  TEST_ASSERT_TRUE(gate.close());
  TEST_ASSERT_TRUE(gate.close());
  TEST_ASSERT_FALSE(gate.claim());
}

void test_consume_closes_and_release_reopens() {
  DoseGate gate;
  gate.open();
  gate.claim();
  gate.consume();
  TEST_ASSERT_FALSE(gate.claimed());
  TEST_ASSERT_FALSE(gate.claim());
  gate.open();
  gate.claim();
  gate.release();
  TEST_ASSERT_TRUE(gate.claim());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_refuses_until_opened);
  RUN_TEST(test_only_one_claim_at_a_time);
  RUN_TEST(test_pending_claim_blocks_close_and_survives_open);
  RUN_TEST(test_closed_gate_refuses);
  RUN_TEST(test_consume_closes_and_release_reopens);
  return UNITY_END();
}
