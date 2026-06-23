#pragma once
#include "../libc/types.h"
#include "ports.h"

class PIT {
public:
    static PIT& Instance();
    void Initialize(uint32_t freq);
    void Tick();
    uint32_t GetTicks() const { return m_ticks; }
    uint32_t GetFrequency() const { return m_frequency; }
    double GetTime() const;

private:
    PIT();
    uint32_t m_ticks;
    uint32_t m_frequency;
};

void timer_install(uint32_t freq = 100);
