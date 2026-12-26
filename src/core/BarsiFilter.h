#pragma once

#include "core/StockData.h"

class BarsiFilter {
public:
    static BestSector classifySector(const Stock& stock);
    static QString sectorName(BestSector sector);
    static StockEvaluation evaluate(const Stock& stock,
                                    const StockFundamentals& fundamentals,
                                    bool applyPvpFilter,
                                    int referenceYear);
};