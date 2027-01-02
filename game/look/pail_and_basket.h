// What one carries in the yard: the bucket for water, and the basket for beans. Both have been used for decades.
#pragma once

#include "game/look/things.h"
#include "game/rules/yard.h"

namespace reclaim {

void add_bucket(const Bucket& bucket, double floor, Corners& to);
// An oval of willow, empty. `at` is the middle of its foot, and its short side looks along `way`.
void add_bean_basket(const beyond::Vector& at, double way, Corners& to);

constexpr double kBasketHigh = 4.0;

}  // namespace reclaim
