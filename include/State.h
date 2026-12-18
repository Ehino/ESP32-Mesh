#pragma once
#include "Color.h"
#include <stdint.h>
#include <tuple>
#include "Config.h"

struct LedState {
    uint32_t version;
    uint32_t author;
    uint32_t authorBoot;
    Color color;

    bool merge(const LedState &other) {
        // У всех плат одинаковый порядок, даже при разделении сети.
        if (std::tie(other.version, other.author, other.authorBoot) <=
            std::tie(version, author, authorBoot)) return false;
        *this = other;
        return true;
    }
};

// Метка времени относится только к последней принятой команде.
struct PendingStart {
    bool active;
    uint32_t at;

    bool ready(uint32_t now) const {
        // После срока разность переполняется и выходит за предел ожидания.
        return active && remaining(at, now) == 0;
    }

    static uint32_t remaining(uint32_t target, uint32_t now) {
        const uint32_t left = target - now;
        return left <= Config::startLeadUs ? left : 0;
    }
};

struct Reading {
    uint32_t boot;
    uint32_t seq;
    uint32_t received;
    uint16_t light;

    bool update(uint32_t b, uint32_t s, uint32_t now, uint16_t value) {
        if (std::tie(b, s) <= std::tie(boot, seq)) return false;
        *this = {b, s, now, value};
        return true;
    }

    bool expired(uint32_t now) const {
        return now - received >= Config::timeoutMs;
    }
};
