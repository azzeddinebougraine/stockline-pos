#include "ProductRepository.hpp"

namespace {

const std::string columns = "SELECT id, name, price_cents, quantity, alert_threshold FROM products ";

Product read(const Statement& row) {
    return {static_cast<int>(row.integer(0)), row.text(1), row.integer(2),
            static_cast<int>(row.integer(3)), static_cast<int>(row.integer(4))};
}

std::vector<Product> collect(Statement& statement) {
    std::vector<Product> products;
    while (statement.step()) products.push_back(read(statement));
    return products;
}

}

ProductRepository::ProductRepository(Database& database) : database_(database) {}

int ProductRepository::add(const Product& product) {
    auto statement = database_.prepare(
        "INSERT INTO products (name, price_cents, quantity, alert_threshold) VALUES (?, ?, ?, ?)");
    statement.bind(1, product.name)
        .bind(2, product.priceCents)
        .bind(3, product.quantity)
        .bind(4, product.alertThreshold)
        .step();
    return database_.lastInsertId();
}

std::optional<Product> ProductRepository::find(int id) {
    auto statement = database_.prepare(columns + "WHERE id = ? AND active = 1");
    statement.bind(1, id);
    if (!statement.step()) return std::nullopt;
    return read(statement);
}

std::vector<Product> ProductRepository::all(const std::string& search) {
    auto statement = database_.prepare(
        columns + "WHERE active = 1 AND instr(lower(name), lower(?)) > 0 ORDER BY name");
    statement.bind(1, search);
    return collect(statement);
}

std::vector<Product> ProductRepository::lowStock() {
    auto statement = database_.prepare(
        columns + "WHERE active = 1 AND quantity <= alert_threshold ORDER BY quantity");
    return collect(statement);
}

bool ProductRepository::restock(int id, int quantity) {
    if (quantity <= 0) return false;
    auto statement = database_.prepare(
        "UPDATE products SET quantity = quantity + ? WHERE id = ? AND active = 1");
    statement.bind(1, quantity).bind(2, id).step();
    return database_.changes() == 1;
}

bool ProductRepository::updatePrice(int id, std::int64_t priceCents) {
    if (priceCents <= 0) return false;
    auto statement = database_.prepare(
        "UPDATE products SET price_cents = ? WHERE id = ? AND active = 1");
    statement.bind(1, priceCents).bind(2, id).step();
    return database_.changes() == 1;
}

bool ProductRepository::remove(int id) {
    auto statement = database_.prepare(
        "UPDATE products SET active = 0, name = name || ' #' || id WHERE id = ? AND active = 1");
    statement.bind(1, id).step();
    return database_.changes() == 1;
}
