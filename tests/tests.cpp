#include "Money.hpp"
#include "SaleService.hpp"

#include <cstdlib>
#include <iostream>

#define CHECK(condition)                                              \
    do {                                                              \
        if (!(condition)) {                                           \
            std::cerr << "Echec ligne " << __LINE__ << '\n';          \
            std::exit(1);                                             \
        }                                                             \
    } while (false)

int main() {
    CHECK(money::parse("12.5") == 1250);
    CHECK(money::parse("7,05") == 705);
    CHECK(!money::parse("abc"));
    CHECK(!money::parse("1.234"));
    CHECK(money::format(705) == "7.05 DH");

    Database database(":memory:");
    ProductRepository products(database);
    SaleService sales(database, products);

    const int milk = products.add({0, "Lait", 700, 10, 2});
    const int bread = products.add({0, "Pain", 120, 3, 5});
    CHECK(products.lowStock().size() == 1);

    const Receipt receipt = sales.checkout({{milk, 2}, {bread, 1}});
    CHECK(receipt.totalCents == 1520);
    CHECK(products.find(milk)->quantity == 8);

    bool rejected = false;
    try {
        sales.checkout({{milk, 1}, {bread, 50}});
    } catch (const SaleError&) {
        rejected = true;
    }
    CHECK(rejected);
    CHECK(products.find(milk)->quantity == 8);
    CHECK(sales.today().salesCount == 1);
    CHECK(sales.today().totalCents == 1520);

    CHECK(products.remove(bread));
    CHECK(!products.find(bread));
    CHECK(products.add({0, "Pain", 150, 4, 1}) > 0);

    std::cout << "OK\n";
}
