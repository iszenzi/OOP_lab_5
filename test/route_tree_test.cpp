#include "lab05/route_tree.hpp"

#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

#include <gtest/gtest.h>

#include "lab05/route.hpp"

namespace lab05 {

using ::testing::PrintToString;

TEST(RouteTest, ComparesOnlyLengthAndPrintsAllFields) {
    const Route route(3.125, "Парк", 12.345678);
    const Route same_length(3.125, "Лес", 20);
    const Route close_length(3.1250001);

    EXPECT_EQ(route, same_length);
    EXPECT_FALSE(route < same_length);
    EXPECT_FALSE(same_length < route);
    EXPECT_LT(route, close_length);
    EXPECT_NE(route, close_length);

    EXPECT_EQ(PrintToString(route), "Парк 3.125 12.3457");
}

TEST(RouteTest_Throw, RejectsInvalidLengthAndTime) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();

    EXPECT_THROW(Route(-1, "Парк", 0), std::invalid_argument);
    EXPECT_THROW(Route(0, "Парк", -1), std::invalid_argument);
    EXPECT_THROW(Route{nan}, std::invalid_argument);
    EXPECT_THROW(Route(2, "Парк", infinity), std::invalid_argument);
    EXPECT_EQ(Route::live_count(), 0);
}

TEST(RouteTreeTest, InsertionStoresAnIndependentRecordFoundByKey) {
    RouteTree tree;
    {
        const Route input(7.5, "Набережная", 85);
        ASSERT_TRUE(tree.Insert(input));
        EXPECT_EQ(tree.size(), 1);
    }
    ASSERT_TRUE(tree.Insert(Route(3, "Парк", 35)));
    EXPECT_EQ(tree.size(), 2);

    const auto found = tree.Find(Route(7.5)).lock();
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(PrintToString(*found), "Набережная 7.5 85");
}

TEST(RouteTreeTest_Fail, DuplicateAndMissingKeysLeaveTreeUnchanged) {
    RouteTree tree;
    EXPECT_FALSE(tree.Remove(Route(7)));
    ASSERT_TRUE(tree.Insert(Route(3, "Парк", 35)));
    EXPECT_FALSE(tree.Insert(Route(3, "Лес", 120)));
    EXPECT_FALSE(tree.Remove(Route(7)));

    const auto missing = tree.Find(Route(7));
    const std::weak_ptr<const Route> empty;
    EXPECT_FALSE(missing.owner_before(empty));
    EXPECT_FALSE(empty.owner_before(missing));
    EXPECT_EQ(tree.size(), 1);
    EXPECT_EQ(PrintToString(tree.Select(AllRoutesCriterion())), "1\nПарк 3 35");
}

TEST(RouteTreeTest, HeightOnEmptyTreeLeafAndSeveralLevels) {
    RouteTree tree;
    EXPECT_EQ(tree.height(), 0);
    EXPECT_EQ(PrintToString(tree.Select(AllRoutesCriterion())), "0");
    tree.Insert(Route(5));
    EXPECT_EQ(tree.height(), 1);
    tree.Insert(Route(2));
    tree.Insert(Route(7));
    tree.Insert(Route(1));
    EXPECT_EQ(tree.height(), 3);
}

TEST(RouteTreeTest, TraversesInAscendingAndDescendingOrder) {
    RouteTree tree;
    tree.Insert(Route(9, "Озеро", 110));
    tree.Insert(Route(3, "Парк", 35));
    tree.Insert(Route(12, "Лес", 150));
    tree.Insert(Route(6, "Река", 70));

    const AllRoutesCriterion all;
    EXPECT_EQ(PrintToString(tree.Select(all)), "4\nПарк 3 35\nРека 6 70\nОзеро 9 110\nЛес 12 150");
    EXPECT_EQ(PrintToString(tree.Select(all, true)), "4\nЛес 12 150\nОзеро 9 110\nРека 6 70\nПарк 3 35");
}

TEST(RouteTreeTest, RemovesLeafSingleChildAndTwoChildrenInOrder) {
    RouteTree tree;
    tree.Insert(Route(8, "Река", 80));
    tree.Insert(Route(4, "Парк", 40));
    tree.Insert(Route(12, "Лес", 120));
    tree.Insert(Route(2, "Сад", 20));
    tree.Insert(Route(6, "Спуск", 60));
    tree.Insert(Route(10, "Луг", 100));
    tree.Insert(Route(11, "Поляна", 110));
    tree.Insert(Route(14, "Холмы", 140));
    const AllRoutesCriterion all;

    ASSERT_TRUE(tree.Remove(Route(2)));
    EXPECT_EQ(tree.size(), 7);
    EXPECT_EQ(
        PrintToString(tree.Select(all)),
        "7\nПарк 4 40\nСпуск 6 60\nРека 8 80\nЛуг 10 100\nПоляна 11 110\nЛес 12 120\nХолмы 14 140"
    );
    ASSERT_TRUE(tree.Remove(Route(4)));
    EXPECT_EQ(tree.size(), 6);
    EXPECT_EQ(
        PrintToString(tree.Select(all)),
        "6\nСпуск 6 60\nРека 8 80\nЛуг 10 100\nПоляна 11 110\nЛес 12 120\nХолмы 14 140"
    );

    const auto removed = tree.Find(Route(8));
    const auto successor = tree.Find(Route(10));
    ASSERT_TRUE(tree.Remove(Route(8)));
    EXPECT_EQ(tree.size(), 5);
    EXPECT_EQ(PrintToString(tree.Select(all)), "5\nСпуск 6 60\nЛуг 10 100\nПоляна 11 110\nЛес 12 120\nХолмы 14 140");
    EXPECT_TRUE(removed.expired());
    const auto new_search = tree.Find(Route(8));
    const std::weak_ptr<const Route> empty;
    EXPECT_FALSE(new_search.owner_before(empty));
    EXPECT_FALSE(empty.owner_before(new_search));
    ASSERT_FALSE(successor.expired());
    EXPECT_EQ(successor.lock(), tree.Find(Route(10)).lock());
}

TEST(RouteTreeTest, CriteriaGiveDifferentSelectionsWithoutChangingTree) {
    RouteTree tree;
    tree.Insert(Route(7, "Река", 85));
    tree.Insert(Route(3, "Парк", 35));
    tree.Insert(Route(12, "Лес", 150));
    tree.Insert(Route(10, "Холмы", 125));

    const RouteTree& read_only_tree = tree;
    const AllRoutesCriterion all;
    const auto before = PrintToString(read_only_tree.Select(all));
    const auto size = tree.size();
    const auto height = tree.height();
    const auto selected = read_only_tree.Select(ShortRouteCriterion(10));

    EXPECT_EQ(before, "4\nПарк 3 35\nРека 7 85\nХолмы 10 125\nЛес 12 150");
    EXPECT_EQ(selected.size(), 2);
    EXPECT_EQ(PrintToString(selected), "2\nПарк 3 35\nРека 7 85");
    EXPECT_EQ(tree.size(), size);
    EXPECT_EQ(tree.height(), height);
    EXPECT_EQ(PrintToString(tree.Select(all)), before);
}

TEST(RouteTreeTest, CriterionWithNoMatchesReturnsEmptySelection) {
    RouteTree tree;
    tree.Insert(Route(3, "Парк", 35));
    tree.Insert(Route(7, "Река", 85));

    const auto selection = tree.Select(ShortRouteCriterion(3));

    EXPECT_TRUE(selection.empty());
    EXPECT_EQ(selection.size(), 0);
    EXPECT_EQ(selection.capacity(), 0);
    EXPECT_EQ(PrintToString(selection), "0");
}

TEST(RouteTreeTest, ReleasesRecordsAfterRemovalAndDestruction) {
    ASSERT_EQ(Route::live_count(), 0);
    Selection selection;
    {
        RouteTree tree;
        tree.Insert(Route(7, "Река", 85));
        tree.Insert(Route(3, "Парк", 35));
        selection = tree.Select(AllRoutesCriterion());
        EXPECT_EQ(Route::live_count(), 2);

        ASSERT_TRUE(tree.Remove(Route(7)));
        EXPECT_EQ(Route::live_count(), 1);
        EXPECT_EQ(selection.size(), 2);
        EXPECT_FALSE(selection.at(0).expired());
        EXPECT_EQ(selection.at(1).lock(), nullptr);
        EXPECT_EQ(PrintToString(selection), "2\nПарк 3 35\n<запись удалена>");
    }
    EXPECT_EQ(Route::live_count(), 0);
    EXPECT_TRUE(selection.at(0).expired());
}

TEST(RouteTreeTest, MovingTransfersRecordsAndLeavesReusableSource) {
    RouteTree source;
    source.Insert(Route(7, "Река", 85));
    const auto record = source.Find(Route(7));
    RouteTree moved(std::move(source));
    EXPECT_EQ(source.size(), 0);
    EXPECT_EQ(source.height(), 0);
    EXPECT_EQ(moved.size(), 1);
    ASSERT_FALSE(record.expired());
    EXPECT_EQ(record.lock(), moved.Find(Route(7)).lock());

    ASSERT_TRUE(source.Insert(Route(3, "Парк", 35)));
    const auto replaced = source.Find(Route(3));
    source = std::move(moved);
    EXPECT_TRUE(replaced.expired());
    EXPECT_EQ(moved.size(), 0);
    EXPECT_EQ(moved.height(), 0);
    EXPECT_EQ(source.size(), 1);
    ASSERT_FALSE(record.expired());
    EXPECT_EQ(record.lock(), source.Find(Route(7)).lock());
}

TEST(SelectionTest, CopyOwnsAnIndependentArrayWithTheSameWeakLinks) {
    RouteTree tree;
    tree.Insert(Route(3));
    tree.Insert(Route(7));
    tree.Insert(Route(12));
    auto original = tree.Select(ShortRouteCriterion(10));
    Selection copy(original);
    Selection assigned;
    assigned.Add(tree.Find(Route(12)));
    assigned = original;

    original.Add(tree.Find(Route(12)));
    EXPECT_EQ(original.size(), 3);
    EXPECT_EQ(copy.size(), 2);
    EXPECT_EQ(assigned.size(), 2);
    EXPECT_EQ(copy.capacity(), 2);
    EXPECT_EQ(assigned.capacity(), 2);
    ASSERT_FALSE(original.at(0).expired());
    EXPECT_EQ(original.at(0).lock(), copy.at(0).lock());
    EXPECT_EQ(original.at(0).lock(), assigned.at(0).lock());

    ASSERT_TRUE(tree.Remove(Route(7)));
    EXPECT_TRUE(original.at(1).expired());
    EXPECT_TRUE(copy.at(1).expired());
    EXPECT_TRUE(assigned.at(1).expired());
    EXPECT_FALSE(copy.at(0).expired());
    EXPECT_FALSE(assigned.at(0).expired());
    EXPECT_EQ(copy.size(), 2);
    EXPECT_EQ(assigned.size(), 2);
}

TEST(SelectionTest, MovingTransfersEntriesAndResetsSizeAndCapacity) {
    RouteTree tree;
    tree.Insert(Route(3));
    tree.Insert(Route(7));
    auto source = tree.Select(AllRoutesCriterion());

    Selection moved(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.capacity(), 0);
    ASSERT_EQ(moved.size(), 2);
    EXPECT_EQ(moved.capacity(), 2);

    source.Add(tree.Find(Route(7)));
    source = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(moved.capacity(), 0);
    ASSERT_EQ(source.size(), 2);
    EXPECT_EQ(source.capacity(), 2);
    ASSERT_FALSE(source.at(0).expired());
    ASSERT_FALSE(source.at(1).expired());
    EXPECT_EQ(source.at(0).lock(), tree.Find(Route(3)).lock());
    EXPECT_EQ(source.at(1).lock(), tree.Find(Route(7)).lock());
}

TEST(SelectionTest_Throw, DoublesCapacityAndRejectsIndicesOutsideSize) {
    RouteTree tree;
    tree.Insert(Route(3));
    tree.Insert(Route(7));
    tree.Insert(Route(12));

    Selection selection;
    EXPECT_THROW(selection.at(0), std::out_of_range);
    selection.Add(tree.Find(Route(3)));
    EXPECT_EQ(selection.capacity(), 1);
    selection.Add(tree.Find(Route(7)));
    EXPECT_EQ(selection.capacity(), 2);
    selection.Add(tree.Find(Route(12)));
    EXPECT_EQ(selection.capacity(), 4);
    EXPECT_EQ(selection.size(), 3);
    ASSERT_FALSE(selection.at(0).expired());
    ASSERT_FALSE(selection.at(1).expired());
    ASSERT_FALSE(selection.at(2).expired());
    EXPECT_EQ(selection.at(0).lock(), tree.Find(Route(3)).lock());
    EXPECT_EQ(selection.at(1).lock(), tree.Find(Route(7)).lock());
    EXPECT_EQ(selection.at(2).lock(), tree.Find(Route(12)).lock());
    EXPECT_THROW(selection.at(3), std::out_of_range);
}

}
