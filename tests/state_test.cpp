#include "State.h"
#include <algorithm>
#include <cassert>
#include <cstdio>

int main() {
    // Все порядки доставки, включая старую команду с большим ID.
    LedState commands[] = {{1, 90, 7, Color::Blue}, {2, 10, 1, Color::Red}, {2, 20, 1, Color::Green}};
    int order[] = {0, 1, 2};
    do {
        LedState node{};
        for (int i : order) {
            node.merge(commands[i]);
            assert(!node.merge(commands[i]));
        }
        assert(node.version == 2 && node.author == 20 && node.color == Color::Green);
    } while (std::next_permutation(order, order + 3));

    LedState survivor{3, 10, 1, Color::Red};
    LedState restarted{};
    assert(!survivor.merge(restarted));
    assert(restarted.merge(survivor) && restarted.color == Color::Red);
    assert(restarted.merge({3, 10, 2, Color::Off}));
    assert(!restarted.merge(survivor));

    // Срок пересекает границу 32-битного счётчика микросекунд.
    const uint32_t start = UINT32_MAX - 50000;
    const uint32_t target = start + Config::startLeadUs;
    PendingStart pending{true, target};
    assert(!pending.ready(start));
    assert(!pending.ready(target - 1));
    assert(pending.ready(target));
    assert(pending.ready(target + 1));
    pending = {true, 0};
    assert(!pending.ready(UINT32_MAX));
    assert(pending.ready(0));
    pending = {true, 1000};
    assert(!pending.ready(500));
    pending.active = false;
    assert(!pending.ready(1000));

    Reading peer{};
    assert(peer.update(1, 5, 10, 123));
    assert(!peer.update(1, 5, 100, 456));
    assert(!peer.update(1, 4, 200, 789));
    assert(peer.light == 123 && peer.received == 10);
    assert(!peer.expired(10 + Config::timeoutMs - 1));
    assert(peer.expired(10 + Config::timeoutMs));
    assert(peer.update(2, 1, UINT32_MAX - 9, 4000));
    assert(!peer.update(1, 99, 1, 0));
    assert(!peer.expired(0));
    assert(peer.expired(Config::timeoutMs - 10));
    puts("OK: scheduled start, merge, reboot, duplicates, timeout, millis rollover");
}
