#pragma once
#include <bits/stdc++.h>

using namespace std;
using namespace std::chrono;

constexpr uint64_t FIRST_TURN_MCS = 980'000;
constexpr uint64_t LIMIT_TURN_MCS = 43'000;

//Time allocated for final adversarial pass
constexpr uint64_t INITIAL_SINGLE_MCS = 50'000;
constexpr uint64_t NEXT_SINGLE_MCS = 8'000;

#define TIME_UNIT microseconds
#define CLOCK_USED system_clock
time_point<CLOCK_USED> turn_start;

#define T_NOW (CLOCK_USED::now())
#define T_DURATION(start,end) (duration_cast<TIME_UNIT>((end) - (start)).count())
