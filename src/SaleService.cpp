#include "SaleService.hpp"

SaleService::SaleService(Database& database, ProductRepository& products)
    : database_(database), products_(products) {}

Receipt SaleService::checkout(const std::vector<CartLine>& cart) {
    if (cart.empty()) throw SaleError("Le panier est vide.");

    Transaction transaction(database_);
    Receipt receipt;

    database_.execute("INSERT INTO sales (total_cents) VALUES (0)");
    receipt.saleId = database_.lastInsertId();

    for (const auto& line : cart) {
        const auto product = products_.find(line.productId);
        if (!product) throw SaleError("Produit introuvable.");
        if (line.quantity <= 0) throw SaleError("Quantité invalide.");
        if (line.quantity > product->quantity) {
            throw SaleError("Stock insuffisant pour " + product->name + ".");
        }

        database_.prepare("UPDATE products SET quantity = quantity - ? WHERE id = ?")
            .bind(1, line.quantity)
            .bind(2, line.productId)
            .step();

        database_.prepare(
                     "INSERT INTO sale_items (sale_id, product_id, quantity, unit_cents) VALUES (?, ?, ?, ?)")
            .bind(1, receipt.saleId)
            .bind(2, line.productId)
            .bind(3, line.quantity)
            .bind(4, product->priceCents)
            .step();

        receipt.lines.push_back({product->name, line.quantity, product->priceCents});
        receipt.totalCents += product->priceCents * line.quantity;
    }

    database_.prepare("UPDATE sales SET total_cents = ? WHERE id = ?")
        .bind(1, receipt.totalCents)
        .bind(2, receipt.saleId)
        .step();

    transaction.commit();
    return receipt;
}

DailySummary SaleService::today() {
    auto statement = database_.prepare(
        "SELECT COUNT(*), COALESCE(SUM(total_cents), 0) FROM sales "
        "WHERE date(created_at) = date('now', 'localtime')");
    statement.step();
    return {static_cast<int>(statement.integer(0)), statement.integer(1)};
}
