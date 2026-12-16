#pragma once

#include "SpiderLeg.h"

// Manual and light modes share one motor layout and one pair of turn routines.
struct RobotLegs {
    SpiderLeg* legs[6];
    explicit RobotLegs(MMap* m_map);
    ~RobotLegs();
    void stand();
    RobotLegs(const RobotLegs&) = delete;
    RobotLegs& operator=(const RobotLegs&) = delete;
};

void turnLeft(SpiderLeg* legs[], int steps);
void turnRight(SpiderLeg* legs[], int steps);
