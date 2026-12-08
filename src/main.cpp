#include "App.hpp"
#include "Console.hpp"

#include <iostream>

int main(int argc, char* argv[]) {
    console::init();
    try {
        Database database(argc > 1 ? argv[1] : "stockline.db");
        ProductRepository products(database);
        SaleService sales(database, products);
        App(products, sales).run();
    } catch (const InputClosed&) {
        std::cout << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Erreur : " << error.what() << '\n';
        return 1;
    }
    return 0;
}
