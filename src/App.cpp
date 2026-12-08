#include "App.hpp"
#include "Console.hpp"
#include "Money.hpp"

namespace {

constexpr int maxId = 1000000000;
constexpr int maxQuantity = 1000000;

}

App::App(ProductRepository& products, SaleService& sales) : products_(products), sales_(sales) {}

void App::run() {
    while (true) {
        console::clear();
        console::header("STOCKLINE  ·  Stock & Caisse");
        console::table({"N°", "Action"}, {{"1", "Nouvelle vente"},
                                          {"2", "Liste des produits"},
                                          {"3", "Ajouter un produit"},
                                          {"4", "Réapprovisionner"},
                                          {"5", "Modifier un prix"},
                                          {"6", "Supprimer un produit"},
                                          {"7", "Alertes de stock"},
                                          {"8", "Bilan du jour"},
                                          {"0", "Quitter"}});
        const auto low = products_.lowStock().size();
        if (low > 0) {
            console::message("● " + std::to_string(low) + " produit(s) en stock faible",
                             Tone::Warning);
        }

        const int choice = console::readInt("Votre choix", 0, 8);
        if (choice == 0) return;

        try {
            switch (choice) {
                case 1: sell(); break;
                case 2: listProducts(); break;
                case 3: addProduct(); break;
                case 4: restock(); break;
                case 5: changePrice(); break;
                case 6: removeProduct(); break;
                case 7: showAlerts(); break;
                case 8: showDailySummary(); break;
            }
        } catch (const SaleError& error) {
            console::message(error.what(), Tone::Danger);
        } catch (const DatabaseError& error) {
            console::message(std::string("Opération impossible : ") + error.what(), Tone::Danger);
        }
        console::pause();
    }
}

void App::showProducts(const std::vector<Product>& list) {
    if (list.empty()) {
        console::message("Aucun produit.", Tone::Muted);
        return;
    }
    std::vector<std::vector<std::string>> rows;
    std::vector<Tone> tones;
    for (const auto& product : list) {
        rows.push_back({std::to_string(product.id), product.name,
                        money::format(product.priceCents), std::to_string(product.quantity),
                        product.isLow() ? "Faible" : "OK"});
        tones.push_back(product.quantity == 0 ? Tone::Danger
                        : product.isLow()     ? Tone::Warning
                                              : Tone::Plain);
    }
    console::table({"ID", "Produit", "Prix", "Stock", "État"}, rows, tones);
}

void App::listProducts() {
    console::header("Produits");
    showProducts(products_.all(console::readText("Rechercher (Entrée = tout)")));
}

void App::addProduct() {
    console::header("Nouveau produit");
    Product product;
    product.name = console::readText("Nom");
    if (product.name.empty()) {
        console::message("Le nom est obligatoire.", Tone::Danger);
        return;
    }
    product.priceCents = console::readMoney("Prix (DH)");
    product.quantity = console::readInt("Quantité", 0, maxQuantity);
    product.alertThreshold = console::readInt("Seuil d'alerte", 0, maxQuantity);
    products_.add(product);
    console::message("✓ Produit ajouté.", Tone::Success);
}

void App::restock() {
    console::header("Réapprovisionnement");
    showProducts(products_.all());
    const int id = console::readInt("ID du produit (0 = annuler)", 0, maxId);
    if (id == 0) return;
    const int quantity = console::readInt("Quantité reçue", 1, maxQuantity);
    if (products_.restock(id, quantity)) {
        console::message("✓ Stock mis à jour.", Tone::Success);
    } else {
        console::message("Produit introuvable.", Tone::Danger);
    }
}

void App::changePrice() {
    console::header("Modifier un prix");
    showProducts(products_.all());
    const int id = console::readInt("ID du produit (0 = annuler)", 0, maxId);
    if (id == 0) return;
    if (products_.updatePrice(id, console::readMoney("Nouveau prix (DH)"))) {
        console::message("✓ Prix mis à jour.", Tone::Success);
    } else {
        console::message("Produit introuvable.", Tone::Danger);
    }
}

void App::removeProduct() {
    console::header("Supprimer un produit");
    showProducts(products_.all());
    const int id = console::readInt("ID du produit (0 = annuler)", 0, maxId);
    if (id == 0) return;
    if (console::readText("Confirmer la suppression (o/n)") != "o") return;
    if (products_.remove(id)) {
        console::message("✓ Produit supprimé.", Tone::Success);
    } else {
        console::message("Produit introuvable.", Tone::Danger);
    }
}

void App::sell() {
    console::header("Nouvelle vente");
    showProducts(products_.all());

    std::vector<CartLine> cart;
    std::int64_t total = 0;
    while (true) {
        const int id = console::readInt("ID du produit (0 = terminer)", 0, maxId);
        if (id == 0) break;
        const auto product = products_.find(id);
        if (!product) {
            console::message("Produit introuvable.", Tone::Danger);
            continue;
        }
        int available = product->quantity;
        for (const auto& line : cart) {
            if (line.productId == id) available -= line.quantity;
        }
        if (available == 0) {
            console::message("Rupture de stock.", Tone::Danger);
            continue;
        }
        const int quantity = console::readInt("Quantité", 1, available);
        cart.push_back({id, quantity});
        total += product->priceCents * quantity;
        console::message("Total provisoire : " + money::format(total), Tone::Accent);
    }

    if (cart.empty() || console::readText("Valider la vente (o/n)") != "o") {
        console::message("Vente annulée.", Tone::Muted);
        return;
    }

    const Receipt receipt = sales_.checkout(cart);
    std::vector<std::vector<std::string>> rows;
    for (const auto& line : receipt.lines) {
        rows.push_back({line.name, std::to_string(line.quantity), money::format(line.unitCents),
                        money::format(line.unitCents * line.quantity)});
    }
    console::header("Ticket n° " + std::to_string(receipt.saleId));
    console::table({"Produit", "Qté", "Prix", "Montant"}, rows);
    console::message("TOTAL : " + money::format(receipt.totalCents), Tone::Success);
}

void App::showAlerts() {
    console::header("Alertes de stock");
    showProducts(products_.lowStock());
}

void App::showDailySummary() {
    const DailySummary summary = sales_.today();
    console::header("Bilan du jour");
    console::table({"Ventes", "Recette"},
                   {{std::to_string(summary.salesCount), money::format(summary.totalCents)}});
}
