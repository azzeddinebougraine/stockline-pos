#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct Product {
    int id = 0;
    std::string name;
    std::int64_t priceCents = 0;
    int quantity = 0;
    int alertThreshold = 0;

    bool isLow() const { return quantity <= alertThreshold; }
};

struct CartLine {
    int productId = 0;
    int quantity = 0;
};

struct ReceiptLine {
    std::string name;
    int quantity = 0;
    std::int64_t unitCents = 0;
};

struct Receipt {
    int saleId = 0;
    std::int64_t totalCents = 0;
    std::vector<ReceiptLine> lines;
};

struct DailySummary {
    int salesCount = 0;
    std::int64_t totalCents = 0;
};
