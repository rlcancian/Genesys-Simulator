#pragma once

#include "tools/dataanalyzer/DataAnalyzerWindow.h"

class DataAnalyzerDesktopWindow final : public DataAnalyzerWindow {
public:
    explicit DataAnalyzerDesktopWindow(Simulator* simulator,
                                      QString& lastDataAnalyzerPath,
                                      QWidget* parent = nullptr);
};
