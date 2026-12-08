#pragma once

#include "tools/optimizer/OptimizerWindow.h"

class OptimizerDesktopWindow final : public OptimizerWindow {
public:
    explicit OptimizerDesktopWindow(Simulator* simulator, QWidget* parent = nullptr);
};
