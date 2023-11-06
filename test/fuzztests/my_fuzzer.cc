#include "third_party/fuzztest/src/fuzztest/fuzztest.h"

static void ThisDoesNotCrash(int a, int b, int c, int d, int e) {
  int i = 0;
  if (a >= 3 && a <= 20) {
    i++;
  }
  if (b >= 150 && b <= 200) {
    i++;
  }
  if (c >= 200 && c <= 250) {
    i++;
  }
  if (d >= 250 && d <= 1000) {
    i++;
  }
  if (e >= 1000 && e <= 2000) {
    i++;
  }

  if (i >= 5) {
    int* adr = new int(3);
    std::cout << *(adr + 3);
  }
}

FUZZ_TEST(MyFuzz, ThisDoesNotCrash)
    .WithDomains(fuzztest::InRange(0, 2000), fuzztest::InRange(0, 2000),
                 fuzztest::InRange(0, 2000), fuzztest::InRange(0, 2000),
                 fuzztest::InRange(0, 2000));