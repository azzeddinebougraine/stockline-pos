#pragma once

#include "ProductRepository.hpp"

class SaleError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class SaleService {
public:
    SaleService(Database& database, ProductRepository& products);

    Receipt checkout(const std::vector<CartLine>& cart);
    DailySummary today();

private:
    Database& database_;
    ProductRepository& products_;
};
