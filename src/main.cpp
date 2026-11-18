#include <iostream>

#include "lab05/route.hpp"
#include "lab05/route_tree.hpp"

int main() {
    lab05::RouteTree tree;
    tree.Insert(lab05::Route(7.5, "Набережная", 85));
    tree.Insert(lab05::Route(3, "Парк", 35));
    tree.Insert(lab05::Route(12, "Лес", 150));
    tree.Insert(lab05::Route(9, "Озеро", 110));
    tree.Insert(lab05::Route(10, "Холмы", 125));

    std::cout << "Лабораторная работа 5. Вариант 16\n";
    std::cout << "Симметричный обход (длина в км, время в мин):\n" << tree.Select(lab05::AllRoutesCriterion()) << '\n';

    const lab05::Selection short_routes = tree.Select(lab05::ShortRouteCriterion(10));
    std::cout << "\nМаршруты короче 10 км:\n" << short_routes << '\n';

    tree.Remove(lab05::Route(7.5));
    std::cout << "\nТа же выборка после удаления маршрута длиной 7.5 км:\n" << short_routes << '\n';
    return 0;
}
