#include <gtest/gtest.h>
#include <cstdlib>
extern "C" { double sum_for_avg(int*, int); int avg_int(int*, int); }

static int g_calls = 0; static double g_last = 0.0;
extern "C" void log_avg(double x) { g_calls++; g_last = x; }

// Driver: "murdareste" stiva ca sa simuleze memorie reziduala (valori reziduale la s)
extern "C" __attribute__((noinline)) void dirty_stack(void) {
    volatile double junk[64];
    for (int i = 0; i < 64; i++) junk[i] = 123456.0;
}

class OrigFixture : public ::testing::Test { protected: void SetUp() override { g_calls = 0; g_last = 0.0; } };

// BUG-1: variabila s neinitializata (linia 7)
TEST_F(OrigFixture, BUG1_UninitializedSum_REQ10_REQ11) {
    int arr[] = {2, 4, 6, 8};
    dirty_stack();
    EXPECT_EQ(avg_int(arr, 4), 5);               // REQ-11
}

// BUG-2: impartire la zero pentru n == 0 (linia 21)
TEST_F(OrigFixture, BUG2_DivisionByZero_nEquals0_REQ12) {
    int arr[] = {10, 20, 30};
    EXPECT_EXIT({ int r = avg_int(arr, 0); std::exit(r == 0 ? 0 : 3); },
                ::testing::ExitedWithCode(0), "");
}

// BUG-3: n negativ -> returneaza -1 in loc de 0 (liniile 28-29)
TEST_F(OrigFixture, BUG3_NegativeN_ShouldReturn0_REQ15) {
    int arr[] = {10, 20, 30};
    dirty_stack();
    EXPECT_EQ(avg_int(arr, -4), 0);
}

// BUG-3b: log_avg primeste valoare reziduala la n negativ
TEST_F(OrigFixture, BUG3b_NegativeN_LogValueIsGarbage_REQ9) {
    int arr[] = {10, 20, 30};
    dirty_stack();
    avg_int(arr, -4);
    EXPECT_EQ(g_calls, 1);
    EXPECT_DOUBLE_EQ(g_last, 0.0);
}

// BUG-4: pointer NULL cu n > 0 -> acces invalid de memorie
TEST_F(OrigFixture, BUG4_NullArray_REQ13) {
    EXPECT_EXIT({ int r = avg_int(nullptr, 3); std::exit(r == 0 ? 0 : 3); },
                ::testing::ExitedWithCode(0), "");
}

// Control: comportamentul corect care functioneaza (sanity)
TEST_F(OrigFixture, CONTROL_ThresholdBreakWorks_REQ5) {
    int arr[] = {600, 401, 500, 500};
    EXPECT_DOUBLE_EQ(sum_for_avg(arr, 4) > 1000.0 ? 1.0 : 0.0, 1.0);
}
