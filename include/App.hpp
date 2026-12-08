#pragma once

#include "SaleService.hpp"

class App {
public:
    App(ProductRepository& products, SaleService& sales);

    void run();

private:
    void showProducts(const std::vector<Product>& list);
    void listProducts();
    void addProduct();
    void restock();
    void changePrice();
    void removeProduct();
    void sell();
    void showAlerts();
    void showDailySummary();

    ProductRepository& products_;
    SaleService& sales_;
};
