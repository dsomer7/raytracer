#include "check.h"
#include "interval.h"

int main() {
    const interval i(1, 3);

    CHECK(near(i.size(), 2));

    // contains: end points count
    CHECK(i.contains(1) && i.contains(2) && i.contains(3));
    CHECK(!i.contains(0.5) && !i.contains(3.5));

    // surrounds: end points don't count
    CHECK(i.surrounds(2));
    CHECK(!i.surrounds(1) && !i.surrounds(3));

    // The default interval is empty: it contains nothing, not even 0.
    CHECK(!interval().contains(0));
    CHECK(!interval::empty.contains(0));
    CHECK(interval::empty.size() < 0);

    // The universe contains everything.
    CHECK(interval::universe.contains(-1e300) && interval::universe.contains(1e300));

    // clamp leaves values inside alone and pushes outside ones to the nearest end.
    CHECK(near(i.clamp(2), 2));
    CHECK(near(i.clamp(-5), 1));
    CHECK(near(i.clamp(10), 3));

    // Enclosing two intervals: the result spans both, even with a gap between them.
    interval both(interval(1, 2), interval(5, 7));
    CHECK(near(both.min, 1) && near(both.max, 7));
    // Enclosing with the empty interval changes nothing.
    interval same(interval::empty, i);
    CHECK(near(same.min, 1) && near(same.max, 3));   

    // expand widens symmetrically.
    interval wider = i.expand(1.0);
    CHECK(near(wider.min, 0.5) && near(wider.max, 3.5));

    static_assert(interval(0, 1).surrounds(0.5));

    return report("interval_test");
}