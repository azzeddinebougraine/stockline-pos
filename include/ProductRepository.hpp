#pragma once

#include "Database.hpp"
#include "Models.hpp"

#include <optional>
#include <vector>

class ProductRepository {
public:
    explicit ProductRepository(Database& database);

    int add(const Product& product);
    std::optional<Product> find(int id);
    std::vector<Product> all(const std::string& search = "");
    std::vector<Product> lowStock();
    bool restock(int id, int quantity);
    bool updatePrice(int id, std::int64_t priceCents);
    bool remove(int id);

private:
    Database& database_;
};
