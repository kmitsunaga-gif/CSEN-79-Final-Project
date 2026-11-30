//
//  stock_book.h
//  CSEN79_StockBook_Project
//
//  Created by Emily Chen on 2026/11/21.
//

#ifndef stock_book_h
#define stock_book_h

#include "order.h"
#include "kit/counters.h"      

#include <iostream>
#include <string>
#include <cassert>
#include <utility> //for pair
#include <algorithm> //for min
#include <cstddef> //for size_t
#include <functional> //for std::greater, std::less
#include <iomanip> //for std::setw() and std::setfill() for printing the prices
#include <optional> //for storing either list iterator or nullopt in IdOrderMap, for O(1) cancelOrder()
#include <unordered_map>

//hand-built core structures
#include "doubly_linked_list.h" //list
#include "vector.h"
#include "AvlMap.h"

//B_tree and singly_linked_list are not in the repo yet, default with using AvlMap and vector
#if __has_include("B_tree.h")
#include "B_tree.h"
#endif
#if __has_include("singly_linked_list.h")
#include "singly_linked_list.h"
#endif

//stl containers
#include <map> //B-tree and map
#include <list>
#include <forward_list> //TODO: compare with using list/vector
#include <vector>


namespace CSEN79_StockBook_team7
{

struct historyTag
{
    char action;
    size_t num; //command number
};

template <typename ForwardList>
struct TailForwardList
{
    using iterator = typename ForwardList::iterator;
    using const_iterator = typename ForwardList::const_iterator;
    
    ForwardList list;
    iterator last; //Points to the last valid element (when non-empty)
    bool has_last = false;
    size_t count = 0; //Tracks the total number of elements/events
    
    void push_front(const std::pair<Order*, historyTag>& val);
    void push_back(const std::pair<Order*, historyTag>& val);
    iterator begin();
    iterator end();
    const_iterator begin() const;
    const_iterator end() const;
    bool empty() const;
    size_t size() const;
};


/*
 NOTE: compile with flags
 -DSTOCK_BOOK_FORWARD if to use TailForwardList; vector is used by default
 -DSTOCK_BOOK_BTREE is to use BTree; AvlMap is used by default
 */

struct HandBuiltTraits
{
#if defined(STOCK_BOOK_BTREE) //if b-tree implementation:
    using BuyBTree = B_tree<long long, doubly_linked_list<Order*>*, 4, std::greater<long long>>;
    using SellBTree = B_tree<long long, doubly_linked_list<Order*>*, 4, std::less<long long>>;
#else
    using BuyBTree = AvlMap<long long, doubly_linked_list<Order*>*, std::greater<long long>>;
    using SellBTree = AvlMap<long long, doubly_linked_list<Order*>*, std::less<long long>>;
#endif
    using OrderList = doubly_linked_list<Order*>;
    using IdOrderMap = AvlMap<Order::id_type, std::optional<OrderList::iterator>>;
#if defined(STOCK_BOOK_FORWARD) //if forward-list implementation:
    using UserHistory = TailForwardList<singly_linked_list<std::pair<Order*, struct historyTag>>>;
#else
    using UserHistory = vector<std::pair<Order*, struct historyTag>>;
#endif
    using UserHistoryMap = AvlMap<std::string, UserHistory*>;
};

// Same as HandBuiltTraits, except the two price-level maps are unbalanced.
struct BstTraits : HandBuiltTraits {
    using BuyBTree  = AvlMap<long long, OrderList*, std::greater<long long>, false>;
    using SellBTree = AvlMap<long long, OrderList*, std::less<long long>,    false>;
};

// Same as HandBuiltTraits, except the ID index is a hash map.
struct HashIdTraits : HandBuiltTraits {
    using IdOrderMap = std::unordered_map<Order::id_type, std::optional<OrderList::iterator>>;
};

struct StdTraits
{
    using BuyBTree = std::map<long long, std::list<Order*>*, std::greater<long long>>;
    using SellBTree = std::map<long long, std::list<Order*>*, std::less<long long>>;
    using OrderList = std::list<Order*>;
    using IdOrderMap = std::map<Order::id_type, std::optional<OrderList::iterator>>;
#if defined(STOCK_BOOK_FORWARD) //if forward-list implementation:
    using UserHistory = TailForwardList<std::forward_list<std::pair<Order*, struct historyTag>>>;
#else
    using UserHistory = std::vector<std::pair<Order*, struct historyTag>>;
#endif
    using UserHistoryMap = std::map<std::string, UserHistory*>;
};

struct Trade
{
    Order::id_type buyId;
    Order::id_type sellId;
    Order::size_type qty;
    long long price;
};

template <typename Traits>
struct stock_book
{
    using BuyBTree = typename Traits::BuyBTree;
    using SellBTree = typename Traits::SellBTree;
    using OrderList = typename Traits::OrderList;
    using IdOrderMap = typename Traits::IdOrderMap;
    using OrderIterOpt = std::optional<typename OrderList::iterator>; //shorthand alias for std::optional<typename OrderList::iterator> {}
    using UserHistory = typename Traits::UserHistory; //a Map mapping String to a List of Order*
    using UserHistoryMap = typename Traits::UserHistoryMap;
    
    //NEW
    template <class T> static auto statsOf(const T& t, int) -> decltype(t.stats()) { return t.stats(); }
    template <class T> static kit::Counters statsOf(const T&, long) { return kit::Counters{}; }
    template <class T> static auto resetOf(T& t, int) -> decltype(t.reset_stats(), void()) { t.reset_stats(); }
    template <class T> static void resetOf(T&, long) {}
    template <class L> static auto listStats(int) -> decltype(L::stats(), kit::Counters{}) { return L::stats(); }
    template <class L> static kit::Counters listStats(long) { return kit::Counters{}; }
    template <class L> static auto listReset(int) -> decltype(L::reset_stats(), void()) { L::reset_stats(); }
    template <class L> static void listReset(long) {}

    kit::Counters totalStats() const {
        kit::Counters t;
        t += statsOf(buyBook, 0);  t += statsOf(sellBook, 0);
        t += statsOf(idOrderMap, 0); t += statsOf(userHistoryMap, 0);
        t += listStats<OrderList>(0);
        return t;
    }
    void resetStats() { 
        resetOf(buyBook,0); 
        resetOf(sellBook,0); 
        resetOf(idOrderMap,0); 
        resetOf(userHistoryMap,0); 
        listReset<OrderList>(0);
    }
    void statsPrint(std::ostream& os) const {
    statsOf(buyBook, 0).print(os, "STATS buy_levels");
    statsOf(sellBook, 0).print(os, "STATS sell_levels");
    statsOf(idOrderMap, 0).print(os, "STATS id_index");
    statsOf(userHistoryMap, 0).print(os, "STATS histories");
    listStats<OrderList>(0).print(os, "STATS order_lists");
}
    // END NEW

    //stack creations
    BuyBTree buyBook;
    SellBTree sellBook;
    UserHistoryMap userHistoryMap;
    IdOrderMap idOrderMap;
    std::vector<Trade> tradeLog;
    
    ~stock_book();
    
    void buyLimit(const std::string& user, Order::id_type id, Order::size_type qty, long long price, size_t num);
    void sellLimit(const std::string& user, Order::id_type id, Order::size_type qty, long long price, size_t num);
    void buyMarket(const std::string& user, Order::id_type id, Order::size_type qty, size_t num);
    void sellMarket(const std::string& user, Order::id_type id, Order::size_type qty, size_t num);
    void cancelOrder(Order::id_type id, size_t num);
    void bookPrint(std::size_t depth) const;
    void historyPrint(const std::string& user, std::size_t n) const;
    void historyPrint(const std::string& user) const;
};

template <typename Traits>
stock_book<Traits>::~stock_book()
{
    // 1. Clean up sellBook price-level lists and the Order objects pointed to by Order* stored
    for (auto it = sellBook.begin(); it != sellBook.end(); ++it)
    {
        OrderList* list = it->second;
        if (list != nullptr)
        {
            for (auto orderIt = list->begin(); orderIt != list->end(); ++orderIt)
            {
                delete (*orderIt);
            }
            delete list;
        }
    }
    
    // 2. Clean up buyBook price-level lists and the Order objects pointed to by Order* stored
    for (auto it = buyBook.begin(); it != buyBook.end(); ++it)
    {
        OrderList* list = it->second;
        if (list != nullptr)
        {
            for (auto orderIt = list->begin(); orderIt != list->end(); ++orderIt)
            {
                delete (*orderIt);
            }
            delete list;
        }
    }
    
    // 3. Clean up all user history lists and their stored history Order* copies
    for (auto it = userHistoryMap.begin(); it != userHistoryMap.end(); ++it)
    {
        auto history = it->second;
        //history is a TailForwardList* / vector*
        if (history != nullptr)
        {
            for (auto histIt = history->begin(); histIt != history->end(); ++histIt)
            {
                delete (*histIt).first;
            }
            delete history;
        }
    }
    
    //buyBook, sellBook, userHistoryMap, idOrderMap, vectors will automatically run their own destructors afterwards since they are stack allocated
    
    // Post-condition: Release heap-allocated Order* and history structures cleanly.
    /*
     - stack creations:
     BuyBTree buyBook;
     SellBTree sellBook;
     UserHistoryMap userHistoryMap;
     IdOrderMap idOrderMap;
     
     - heap creations:
     1) OrderList
     in B-trees that store pointers to orders of the same price
     2) TailForwardList
     in map UserHistoryMap that stores pair{Order*,historyTag}(as the value) to a username(as the key)
     using forward_list = std::forward_list<std::pair<Order*, historyTag>>;
     using UserHistoryMap = std::map<std::string, TailForwardList<forward_list>>;
     */
}

template <typename Traits>
void stock_book<Traits>::buyLimit(const std::string& user, Order::id_type id, Order::size_type qty, long long price, size_t num)
{
    //Pre-condition: id and qty are positive integers; price is a positive long long
    assert((id > 0) && (qty > 0) && (price > 0));
    
    if(idOrderMap.find(id) != idOrderMap.end()) //if id existed
    {
        std::cout << "ERROR duplicate id " << id << std::endl;
        return;
    }
    
    //create Order object (heap creation)
    Order* current = new Order(id, price, qty, user);
    Order* copy = new Order(*current);
    
    //append Order copy in buyer's HISTORY to print "#<n> PLACE <id> BUY <qty> <price>"
    typename UserHistoryMap::iterator userHistoryMap_it = userHistoryMap.find(user);
    if(userHistoryMap_it != userHistoryMap.end()) //user is inserted and userHistory has been created
    {
        //'b' means "PLACE...BUY"
        historyTag tag{'b',num};
        userHistoryMap_it->second->push_back(std::make_pair(copy, tag));
    }
    else
    {
        auto userHistory = new UserHistory;
        historyTag tag{'b', num};
        userHistory->push_back(std::make_pair(copy, tag));
        userHistoryMap_it = userHistoryMap.insert(std::make_pair(user, userHistory)).first; //insert and update userHistoryMap_it to point to inserted
    }
    
    //match and fill from the best sell orders, any ask_price <= price
    while (!sellBook.empty() && (qty > 0)) //match until qty == 0 OR book ran out of matches
    {
        typename SellBTree::iterator bestIt = sellBook.begin(); //from lowest-to-highest priced orders
        long long bestPrice = bestIt->first; //dereference a map iterator yields a std::pair<Key, Value>
        if(bestPrice <= price) //if match
        {
            OrderList* bestOrders = bestIt->second; //get the list of best opposite orders
            if(bestOrders->empty()) //if list is empty
            {
                delete bestOrders; //deallocate list
                sellBook.erase(bestIt); //deallocate B-tree node
                continue;
            }
            
            Order* oldestOrderAtBest = bestOrders->front(); //get the oldest order
            Order::size_type filled = std::min(oldestOrderAtBest->get_shares(), qty); //get amount of filled shared
            
            //append #<n> FILL <id> <fill_qty> <trade_price> in buyer & seller's HISTORY
            //userHistoryMap_it points to a pair of the buyer's name and History
            //'f' means "FILL..."
            Order* buyCopy = new Order(id, bestPrice, filled, user);
            historyTag tag{'f', num};
            userHistoryMap_it->second->push_back(std::make_pair(buyCopy, tag)); //append to buyer's History
            
            Order::id_type sellID = oldestOrderAtBest->get_id();
            std::string seller = oldestOrderAtBest->get_user();
            Order* sellCopy = new Order(sellID, bestPrice, filled, seller);
            userHistoryMap_it = userHistoryMap.find(seller);
            userHistoryMap_it->second->push_back(std::make_pair(sellCopy, tag)); //append to seller's History
            
            //prepare for printing price
            long long dollars = bestPrice / 100;
            long long cents = bestPrice % 100;
            
            //print one line of TRADE <buy id> <sell id> <qty> <price>
            std::cout << "TRADE " << id << " " << sellID << " " << filled << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
            tradeLog.push_back({id, sellID, filled, bestPrice});

            //fill both orders
            oldestOrderAtBest->reduceShares(filled);
            current->reduceShares(filled);
            
            if (oldestOrderAtBest->isFilled()) //if ask is completely filled
            {
                //update in idOrderMap, and pop that order from its list in buy/bid B-tree
                auto mapIt = idOrderMap.find(sellID);
                if (mapIt != idOrderMap.end())
                {
                    mapIt->second = std::nullopt; //invariance: orders no longer active have their second as nullptr(std::nullopt) in idOrderMap
                }
                
                bestOrders->pop_front(); //remove from list
                delete oldestOrderAtBest; //deallocate object
                
                if(bestOrders->empty()) //if list is now empty, remove the node from sell/ask B-tree
                {
                    delete bestOrders; //deallocate list
                    sellBook.erase(bestIt); //unlink and deallocate node
                }
            }
            
            userHistoryMap_it = userHistoryMap.find(user); //points to buyer
            qty -= filled; //while-loop condition
        }
        else
        {
            break;
        }
    }
    
    //qty now holds the unfilled qty
    if(qty > 0)
    {
        current->setShares(qty);
        //rest by pushing the updated Order into the buy/bid B-tree
        typename BuyBTree::iterator buyBook_it = buyBook.find(price);
        typename OrderList::iterator restingIt; //list iterator that points to where the resting order lives in OrderList
        
        if (buyBook_it != buyBook.end()) //if this price level already exists at buyBook_it
        {
            //invariance: buyBook and sellBook never retain a node whose OrderList* is null or empty
            auto orderList = buyBook_it->second;
            orderList->push_back(current); //push order to list
            restingIt = orderList->end();
            --restingIt; //restingIt now points to where the resting order lives in OrderList
        }
        else
        {
            OrderList* temp = new OrderList; //heap creation
            temp->push_back(current); //push order to list
            restingIt = temp->end();
            --restingIt; //restingIt now points to where the resting order lives in OrderList
            buyBook.insert(std::make_pair(price, temp)); //insert to buy/bid B-tree
        }
        //insert the Order's id and list iterator pointing to that Order as key and value pair to the idOrderMap
        idOrderMap.insert(std::make_pair(id, OrderIterOpt{restingIt}));
        
        //prepare for printing price
        long long dollars = price / 100;
        long long cents = price % 100;
        
        //print REST <id> <qty> <price>
        std::cout << "REST " << id << " " << qty << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
    }
    else if(qty == 0)
    {
        delete current;
        
        //insert the Order's id and nullptr(std::nullopt) to the idOrderMap (for duplicate ID check)
        idOrderMap.insert(std::make_pair(id, OrderIterOpt{std::nullopt}));
    }
    return;
    /* Post-condition of buyLimit():
     1) check inputs (id not existed; assert pre-conditions), create Order object (heap creation)
     - print ERROR duplicate id <id> if id existed
     - make a copy/snapshot of Order(also heap creation)
     - append pointer to copy in buyer’s HISTORY, for printing #<n> PLACE <id> BUY <qty> <price>
     2) match and fill from the best sell orders, as a limit order (any ask_price <= price)
     - front, reduce (or pop_front), until qty == 0 OR book ran out of matches
     - reduceShares(lowest(qty, ask_qty)) for both orders
     - if ask is completely filled, pop that order from sell/ask B-tree (remove from list, and remove the price level from B-tree if necessary)
     - append #<n> FILL <id> <fill_qty> <trade_price> in buyer & seller's HISTORY
     - for each fill, print one line of TRADE <buy id> <sell id> <qty> <price>
     3) if there’s remaining, rest by pushing the Order into the buy/bid B-tree
     - insert the Order's id and list iterator pointing to that Order as key and value pair to the idOrderMap
     - print REST <id> <qty> <price>
     4) if there's no remaining, insert the Order's id and nullptr(std::nullopt) to the idOrderMap (for duplicate ID checks)
     */
    
    
}

template <typename Traits>
void stock_book<Traits>::sellLimit(const std::string& user, Order::id_type id, Order::size_type qty, long long price, size_t num)
{
    //Pre-condition: id and qty are positive integers; price is a positive long long
    assert((id > 0) && (qty > 0) && (price > 0));
    
    if(idOrderMap.find(id) != idOrderMap.end()) //if id existed
    {
        std::cout << "ERROR duplicate id " << id << std::endl;
        return;
    }
    
    //create Order object (heap creation)
    Order* current = new Order(id, price, qty, user);
    Order* copy = new Order(*current);
    
    //append Order copy in user's HISTORY to print "#<n> PLACE <id> SELL <qty> <price>"
    typename UserHistoryMap::iterator userHistoryMap_it = userHistoryMap.find(user);
    if(userHistoryMap_it != userHistoryMap.end()) //user is inserted and history (TailForwardList) has been created
    {
        //'s' means "PLACE...SELL"
        historyTag tag{'s', num};
        userHistoryMap_it->second->push_back(std::make_pair(copy, tag));
    }
    else
    {
        auto userHistory = new UserHistory; //heap creation
        historyTag tag{'s', num};
        userHistory->push_back(std::make_pair(copy, tag));
        userHistoryMap_it = userHistoryMap.insert(std::make_pair(user, userHistory)).first; //insert and update userHistoryMap_it to point to inserted
    }
    
    //match and fill from the best buy orders, any bid_price >= price
    while (!buyBook.empty() && (qty > 0)) //match until qty == 0 OR book ran out of matches
    {
        typename BuyBTree::iterator bestIt = buyBook.begin(); //from highest-to-lowest priced orders
        long long bestPrice = bestIt->first; //dereference a map iterator yields a std::pair<Key, Value>
        if(bestPrice >= price) //if match
        {
            OrderList* bestOrders = bestIt->second; //get the list of best opposite orders
            if(bestOrders->empty()) //if list is empty
            {
                delete bestOrders; //deallocate list
                buyBook.erase(bestIt); //deallocate B-tree node
                continue;
            }
            
            Order* oldestOrderAtBest = bestOrders->front(); //get the oldest order
            Order::size_type filled = std::min(oldestOrderAtBest->get_shares(), qty); //get amount of filled shared
            
            //append #<n> FILL <id> <fill_qty> <trade_price> in buyer & seller's HISTORY
            //userHistoryMap_it points to a pair of the seller's name and History
            //'f' means "FILL..."
            Order* sellCopy = new Order(id, bestPrice, filled, user);
            historyTag tag{'f', num};
            userHistoryMap_it->second->push_back(std::make_pair(sellCopy, tag)); //append to seller's History
            
            Order::id_type buyID = oldestOrderAtBest->get_id();
            std::string buyer = oldestOrderAtBest->get_user();
            Order* buyCopy = new Order(buyID, bestPrice, filled, buyer);
            userHistoryMap_it = userHistoryMap.find(buyer);
            userHistoryMap_it->second->push_back(std::make_pair(buyCopy, tag)); //append to buyer's History
            
            //prepare for printing price
            long long dollars = bestPrice / 100;
            long long cents = bestPrice % 100;
            
            //print one line of TRADE <buy id> <sell id> <qty> <price>
            std::cout << "TRADE " << buyID << " " << id << " " << filled << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
            tradeLog.push_back({buyID, id, filled, bestPrice});

            //fill both orders
            oldestOrderAtBest->reduceShares(filled);
            current->reduceShares(filled);
            
            if (oldestOrderAtBest->isFilled()) //if bid is completely filled
            {
                //update in idOrderMap, and pop that order from its list in sell/ask B-tree
                auto mapIt = idOrderMap.find(buyID);
                if (mapIt != idOrderMap.end())
                {
                    mapIt->second = std::nullopt; //invariance: orders no longer active have their second as nullptr(std::nullopt) in idOrderMap
                }
                
                bestOrders->pop_front(); //remove from list
                delete oldestOrderAtBest; //deallocate object
                
                if(bestOrders->empty()) //if list is now empty, remove the node from buy/bid B-tree
                {
                    delete bestOrders; //deallocate list
                    buyBook.erase(bestIt); //unlink and deallocate node
                }
            }
            
            userHistoryMap_it = userHistoryMap.find(user); //points to seller
            qty -= filled; //while-loop condition
        }
        else
        {
            break;
        }
    }
    
    //qty now holds the unfilled qty
    if(qty > 0)
    {
        current->setShares(qty);
        //rest by pushing the updated Order into the sell/ask B-tree
        typename SellBTree::iterator sellBook_it = sellBook.find(price);
        typename OrderList::iterator restingIt; //list iterator that points to where the resting order lives in OrderList
        
        if(sellBook_it != sellBook.end()) //if this price level already exists at it
        {
            //invariance: buyBook and sellBook never retain a node whose OrderList* is null or empty
            auto orderList = sellBook_it->second;
            orderList->push_back(current);
            restingIt = orderList->end();
            --restingIt; //restingIt now points to where the resting order lives in OrderList
        }
        else
        {
            OrderList * temp = new OrderList; //heap creation
            temp->push_back(current); //push order to list
            restingIt = temp->end();
            --restingIt; //restingIt now points to where the resting order lives in OrderList
            sellBook.insert(std::make_pair(price, temp)); //insert to sell/ask B-tree
        }
        //insert the Order's id and list iterator pointing to that Order as key and value pair to the idOrderMap
        idOrderMap.insert(std::make_pair(id, OrderIterOpt{restingIt}));
        
        //prepare for printing price
        long long dollars = price / 100;
        long long cents = price % 100;
        
        //print REST <id> <qty> <price>
        std::cout << "REST " << id << " " << qty << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
    }
    else if(qty == 0)
    {
        delete current;
        
        //insert the Order's id and nullptr(std::nullopt) to the idOrderMap (for duplicate ID check)
        idOrderMap.insert(std::make_pair(id, OrderIterOpt{std::nullopt}));
    }
    
    return;
    /* Post-condition of sellLimit():
     1) check inputs (id not existed; assert pre-conditions), create Order object (heap creation)
     - print ERROR duplicate id <id> if id existed
     - make a copy/snapshot of Order(also heap creation)
     - append pointer to copy in seller’s  HISTORY, for printing #<n> PLACE <id> SELL <qty> <price>
     2) match and fill from the best buy orders, as a limit order (any bid_price >= price)
     - front, reduce (or pop_front), until qty == 0 OR book ran out of matches
     - reduceShares(lowest(qty, ask_qty)) for both orders
     - if bid is completely filled, pop that order from buy/bid B-tree (remove from list, and remove the price level from B-tree if necessary)
     - append #<n> FILL <id> <fill_qty> <bid_price> in buyer & seller's HISTORY
     - for each fill, print one line of TRADE <buy id> <sell id> <qty> <price>
     3) if there’s remaining, rest by pushing the Order into the sell/ask B-tree
     - insert the Order's id and list iterator pointing to that Order as key and value pair to the idOrderMap
     - print REST <id> <qty> <price>
     4) if there's no remaining, insert the Order's id and nullptr(std::nullopt) to the idOrderMap (for duplicate ID checks)
     */
}

template <typename Traits>
void stock_book<Traits>::buyMarket(const std::string& user, Order::id_type id, Order::size_type qty, size_t num)
{
    //Pre-condition: id and qty are positive integers
    assert((id > 0) && (qty > 0));
    if(idOrderMap.find(id) != idOrderMap.end()) //if id existed
    {
        std::cout << "ERROR duplicate id " << id << std::endl;
        return;
    }
    
    //create Order object (heap creation)
    Order* current = new Order(id, 0, qty, user); //for historyPrint, price set to 0 means MKT
    Order* copy = new Order(*current);
    
    //append Order copy in user's HISTORY to print "#<n> PLACE <id> BUY <qty> MKT"
    typename UserHistoryMap::iterator userHistoryMap_it = userHistoryMap.find(user);
    if(userHistoryMap_it != userHistoryMap.end()) //user is inserted and history (TailForwardList) has been created
    {
        //'b' means "PLACE...BUY"
        historyTag tag{'b', num};
        userHistoryMap_it->second->push_back(std::make_pair(copy, tag));
    }
    else
    {
        auto userHistory = new UserHistory; //heap creation
        historyTag tag{'b', num};
        userHistory->push_back(std::make_pair(copy, tag));
        userHistoryMap_it = userHistoryMap.insert(std::make_pair(user, userHistory)).first; //insert and update userHistoryMap_it to point to inserted
    }
    
    //match and fill from the best sell orders, any price
    while (!sellBook.empty() && (qty > 0)) //match until qty == 0 OR book ran out of matches
    {
        typename SellBTree::iterator bestIt = sellBook.begin(); //from lowest-to-highest priced orders
        long long bestPrice = bestIt->first; //dereference a map iterator yields a std::pair<Key, Value>
        OrderList* bestOrders = bestIt->second; //get the list of best opposite orders
        if(bestOrders->empty()) //if list is empty
        {
            delete bestOrders; //deallocate list
            sellBook.erase(bestIt); //deallocate B-tree node
            continue;
        }
        
        Order* oldestOrderAtBest = bestOrders->front(); //get the oldest order
        Order::size_type filled = std::min(oldestOrderAtBest->get_shares(), qty); //get amount of filled shared
        
        //append #<n> FILL <id> <fill_qty> <trade_price> in buyer & seller's HISTORY
        //userHistoryMap_it points to a pair of the buyer's name and History
        Order* buyCopy = new Order(id, bestPrice, filled, user);
        historyTag tag{'f', num};
        userHistoryMap_it->second->push_back(std::make_pair(buyCopy, tag)); //append to buyer's History
        
        Order::id_type sellID = oldestOrderAtBest->get_id();
        std::string seller = oldestOrderAtBest->get_user();
        Order* sellCopy = new Order(sellID, bestPrice, filled, seller);
        userHistoryMap_it = userHistoryMap.find(seller);
        userHistoryMap_it->second->push_back(std::make_pair(sellCopy, tag)); //append to seller's History
        
        //prepare for printing price
        long long dollars = bestPrice / 100;
        long long cents = bestPrice % 100;
        
        //print one line of TRADE <buy id> <sell id> <qty> <price>
        std::cout << "TRADE " << id << " " << sellID << " " << filled << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
        tradeLog.push_back({id, sellID, filled, bestPrice});

        //fill both orders
        oldestOrderAtBest->reduceShares(filled);
        current->reduceShares(filled);
        
        if (oldestOrderAtBest->isFilled()) //if ask is completely filled
        {
            //pop that order from its list in sell/ask B-tree
            bestOrders->pop_front(); //remove from list
            delete oldestOrderAtBest; //deallocate object
            
            auto mapIt = idOrderMap.find(sellID);
            if (mapIt != idOrderMap.end())
            {
                mapIt->second = std::nullopt; //invariance: orders no longer active have their second as nullptr(std::nullopt) in idOrderMap
            }
            
            if(bestOrders->empty()) //if list is now empty, remove the node from sell/ask B-tree
            {
                delete bestOrders; //deallocate list
                sellBook.erase(bestIt); //unlink and deallocate node
            }
        }
        
        userHistoryMap_it = userHistoryMap.find(user); //points to buyer
        qty -= filled; //while-loop condition
    }
    
    //insert the Order's id and nullptr to the idOrderMap (for duplicate ID check)
    idOrderMap.insert(std::make_pair(id, OrderIterOpt{std::nullopt}));
    
    if(qty > 0) //if unfilled > 0
    {
        //qty now holds the unfilled qty
        current->setShares(qty);
        
        //append #<n> UNFILLED <id> <qty> in user's HISTORY
        //'u' means "UNFILLED..."
        userHistoryMap_it = userHistoryMap.find(user);
        historyTag tag{'u', num};
        userHistoryMap_it->second->push_back(std::make_pair(current, tag));
        
        //print UNFILLED <id> <unfilled_qty>
        std::cout << "UNFILLED " << id << " " << qty << std::endl;
        
        //discard the unfilled
    }
    else //if unfilled == 0
    {
        delete current;
    }
    
    return;
    /* Post-condition of buyMarket():
     1) check inputs (id not existed; assert pre-conditions), create Order object (heap creation)
     - print ERROR duplicate id <id> if id existed
     - append Order copy, #<n> PLACE <id> BUY <qty> MKT in buyer’s HISTORY
     - for historyPrint, price set to 0 means MKT because limit orders can't set price to 0 (precondition check)
     2) match and fill from lowest-to-highest priced orders in sell/ask B-tree, as a market order
     - front(), reduceShares() (or and pop_front()), until qty == 0 OR reaching end of book
     - reduceShares(lowest(qty, ask_qty)) for both orders
     - if ask is completely filled, pop that order from sell/ask B-tree (remove from list, and remove the price level from B-tree if necessary)
     - append #<n> FILL <id> <fill_qty> <trade_price> in buyer & seller's HISTORY
     - for each fill, print one line of TRADE <buy id> <sell id> <qty> <price>
     3) if anything is left over, record then discard the unfilled
     - append the Order* directly (not a copy/snapshot) in buyer’s HISTORY
     - print UNFILLED <id> <unfilled_qty>
     - insert the Order's id and nullptr(std::nullopt) to the idOrderMap (for duplicate ID checks)
     */
}

template <typename Traits>
void stock_book<Traits>::sellMarket(const std::string& user, Order::id_type id, Order::size_type qty, size_t num)
{
    //Pre-condition: id and qty are positive integers
    assert((id > 0) && (qty > 0));
    if(idOrderMap.find(id) != idOrderMap.end()) //if id existed
    {
        std::cout << "ERROR duplicate id " << id << std::endl;
        return;
    }
    
    //create Order object (heap creation)
    Order* current = new Order(id, 0, qty, user); //for historyPrint, price set to 0 means MKT
    Order* copy = new Order(*current);
    
    //append Order copy in user's HISTORY to print "#<n> PLACE <id> SELL <qty> MKT"
    typename UserHistoryMap::iterator userHistoryMap_it = userHistoryMap.find(user);
    if(userHistoryMap_it != userHistoryMap.end()) //user is inserted and history (TailForwardList) has been created
    {
        //'s' means "PLACE...SELL"
        historyTag tag{'s', num};
        userHistoryMap_it->second->push_back(std::make_pair(copy, tag));
    }
    else
    {
        auto userHistory = new UserHistory; //heap creation
        historyTag tag{'s', num};
        userHistory->push_back(std::make_pair(copy, tag));
        userHistoryMap_it = userHistoryMap.insert(std::make_pair(user, userHistory)).first; //insert and update userHistoryMap_it to point to inserted
    }
    
    //match and fill from the best buy orders, any price
    while (!buyBook.empty() && (qty > 0)) //match until qty == 0 OR book ran out of matches
    {
        typename BuyBTree::iterator bestIt = buyBook.begin(); //from highest-to-lowest priced orders
        long long bestPrice = bestIt->first; //dereference a map iterator yields a std::pair<Key, Value>
        OrderList* bestOrders = bestIt->second; //get the list of best opposite orders
        if(bestOrders->empty()) //if list is empty
        {
            delete bestOrders; //deallocate list
            buyBook.erase(bestIt); //deallocate B-tree node
            continue;
        }
        
        Order* oldestOrderAtBest = bestOrders->front(); //get the oldest order
        Order::size_type filled = std::min(oldestOrderAtBest->get_shares(), qty); //get amount of filled shared
        
        //append #<n> FILL <id> <fill_qty> <trade_price> in buyer & seller's HISTORY
        //userHistoryMap_it points to a pair of the seller's name and History
        Order* sellCopy = new Order(id, bestPrice, filled, user);
        historyTag tag{'f', num};
        userHistoryMap_it->second->push_back(std::make_pair(sellCopy, tag)); //append to seller's History
        
        Order::id_type buyID = oldestOrderAtBest->get_id();
        std::string buyer = oldestOrderAtBest->get_user();
        Order* buyCopy = new Order(buyID, bestPrice, filled, buyer);
        userHistoryMap_it = userHistoryMap.find(buyer);
        userHistoryMap_it->second->push_back(std::make_pair(buyCopy, tag)); //append to buyer's History
        
        //prepare for printing price
        long long dollars = bestPrice / 100;
        long long cents = bestPrice % 100;
        
        //print one line of TRADE <buy id> <sell id> <qty> <price>
        std::cout << "TRADE " << buyID << " " << id << " " << filled << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
        tradeLog.push_back({buyID, id, filled, bestPrice});
        
        //fill both orders
        oldestOrderAtBest->reduceShares(filled);
        current->reduceShares(filled);
        
        if (oldestOrderAtBest->isFilled()) //if bid is completely filled
        {
            //pop that order from its list in buy/bid B-tree
            bestOrders->pop_front(); //remove from list
            delete oldestOrderAtBest; //deallocate object
            
            auto mapIt = idOrderMap.find(buyID);
            if (mapIt != idOrderMap.end())
            {
                mapIt->second = std::nullopt; //invariance: orders no longer active have their second as nullptr(std::nullopt) in idOrderMap
            }
            
            if(bestOrders->empty()) //if list is now empty, remove the node from buy/bid B-tree
            {
                delete bestOrders; //deallocate list
                buyBook.erase(bestIt); //unlink and deallocate node
            }
        }
        
        userHistoryMap_it = userHistoryMap.find(user); //points to seller
        qty -= filled; //while-loop condition
    }
    
    //insert the Order's id and nullptr to the idOrderMap (for duplicate ID check)
    idOrderMap.insert(std::make_pair(id, OrderIterOpt{std::nullopt}));
    
    if(qty > 0) //if unfilled > 0
    {
        //qty now holds the unfilled qty
        current->setShares(qty);
        
        //append #<n> UNFILLED <id> <qty> in user's HISTORY
        //'u' means "UNFILLED..."
        userHistoryMap_it = userHistoryMap.find(user);
        historyTag tag{'u', num};
        userHistoryMap_it->second->push_back(std::make_pair(current, tag));
        
        //print UNFILLED <id> <unfilled_qty>
        std::cout << "UNFILLED " << id << " " << qty << std::endl;
        
        //discard the unfilled
    }
    else //if unfilled == 0
    {
        delete current;
    }
    
    return;
    /* Post-condition of sellMarket():
     1) check inputs (id not existed; assert pre-conditions), create Order object (heap creation)
     - print ERROR duplicate id <id> if id existed
     - append Order copy, #<n> PLACE <id> SELL <qty> MKT in seller’s HISTORY
     - for historyPrint, price set to 0 means MKT because limit orders can't set price to 0 (precondition check)
     2) match and fill from highest-to-lowest priced orders in buy/bid B-tree, as a market order
     - front(), reduceShares() (or and pop_front()), until qty == 0 OR reaching end of book
     - reduceShares(lowest(qty, ask_qty)) for both orders
     - if bid is completely filled, pop that order from buy/bid B-tree (remove from list, and remove the price level from B-tree if necessary)
     - append #<n> FILL <id> <fill_qty> <bid_price> in buyer & seller's HISTORY
     - for each fill, print one line of TRADE <buy id> <sell id> <qty> <price>
     3) if anything is left over, record then discard the unfilled
     - append the Order* directly (not a copy/snapshot) in seller’s HISTORY
     - print UNFILLED <id> <unfilled_qty>
     - insert the Order's id and nullptr(std::nullopt) to the idOrderMap (for duplicate ID checks)
     */
}

template <typename Traits>
void stock_book<Traits>::cancelOrder(Order::id_type id, size_t num)
{
    //Pre-condition: id is a positive integer
    assert(id > 0);
    
    //using map, retrieve Order* with input id
    typename IdOrderMap::iterator idOrderMap_it = idOrderMap.find(id);
    if((idOrderMap_it == idOrderMap.end()) || (idOrderMap_it->second == std::nullopt)) //if not found OR that id belonged to a market/canceled/filled order (invariance)
    {
        std::cout << "ERROR unknown order " << id << std::endl;
        return;
    }
    else
    {
        Order* orderPtr = *(*(idOrderMap_it->second));
        typename OrderList::iterator orderListIt = *(idOrderMap_it->second);
  
        //locate node with (Order->getPrice) in both Buy/Bid and Sell/Ask B-tree
        long long targetPrice = orderPtr->get_price();
        
        //targetPrice won't be in both books when cancelOrder() is called
        //first, search in sellBook
        typename SellBTree::iterator sellFind = sellBook.find(targetPrice);
        if(sellFind != sellBook.end()) //if found in sellBook
        {
            Order::size_type remaining_qty = orderPtr->get_shares();
            std::string seller = orderPtr->get_user();
            
            //print CANCELLED <id> <remaining_qty>
            std::cout << "CANCELLED " << id << " " << remaining_qty << std::endl;
            
            //append #<n> CANCEL <id> <qty> in seller's HISTORY
            auto userHistoryMap_it = userHistoryMap.find(seller);
            //'c' means "CANCEL..."
            historyTag tag{'c', num};
            userHistoryMap_it->second->push_back(std::make_pair(orderPtr, tag)); //append to seller's History
            
            //pop the order from sell/ask B-tree (remove from list, and remove the price level from B-tree if necessary)
            sellFind->second->erase(orderListIt); //unlink/erase from list, O(1) with iterator
            idOrderMap_it->second = std::nullopt; //invariance: orders no longer active have their second as nullptr(std::nullopt) in idOrderMap
            
            if(sellFind->second->empty()) //if list is now empty, remove the node from sell/ask B-tree
            {
                delete sellFind->second; //deallocate list
                sellBook.erase(sellFind); //unlink and deallocate node
            }
        }
        else
        {
            //search in buyBook
            typename BuyBTree::iterator buyFind = buyBook.find(targetPrice);
            if(buyFind != buyBook.end()) //if found in buyBook
            {
                Order::size_type remaining_qty = orderPtr->get_shares();
                std::string buyer = orderPtr->get_user();
                
                //print CANCELLED <id> <remaining_qty>
                std::cout << "CANCELLED " << id << " " << remaining_qty << std::endl;
                
                //append #<n> CANCEL <id> <qty> in buyer's HISTORY
                auto userHistoryMap_it = userHistoryMap.find(buyer);
                //'c' means "CANCEL..."
                historyTag tag{'c', num};
                userHistoryMap_it->second->push_back(std::make_pair(orderPtr, tag)); //append to buyer's History
                
                //pop the order from buy/bid B-tree (remove from list, and remove the price level from B-tree if necessary)
                buyFind->second->erase(orderListIt); //unlink/erase from list, O(1) with iterator
                idOrderMap_it->second = std::nullopt; //invariance: orders no longer active have their second as nullptr(std::nullopt) in idOrderMap
                
                if(buyFind->second->empty()) //if list is now empty, remove the node from buy/bid B-tree
                {
                    delete buyFind->second; //deallocate list
                    buyBook.erase(buyFind); //unlink and deallocate node
                }
            }
            else
            {
                //not found in both books, print ERROR unknown order <id>
                std::cout << "ERROR unknown order " << id << std::endl;
            }
        }
    }
    
    return;
    /* Post-condition of cancelOrder():
     1) using IdOrderMap, retrieve Order* with input id
     - if not found (id doesn't exist), print ERROR unknown order <id>
     - class invariant: if Order* == nullptr, that id belonged to a market/canceled/filled order
     2) locate node with (Order->getPrice) in both Buy/Bid and Sell/Ask B-tree
     - if found, print CANCELLED <id> <remaining_qty>, append the Order* directly (not a copy/snapshot) in owner’s HISTORY, pop that order from B-tree (remove from list, and remove the price level from B-tree if necessary)
     - if not found in both books, print ERROR unknown order <id>
     */
}

template <typename Traits>
void stock_book<Traits>::bookPrint(size_t depth) const
{
    //Pre-condition: depth is a positive integer
    assert(depth > 0);
    
    //lists up to depth from lowest to highest SELL/ASK price levels
    size_t sellDepth = (sellBook.size() < depth)? sellBook.size() : depth;
    typename SellBTree::const_iterator sellBook_it = sellBook.begin();
    for(size_t i=0; i<sellDepth; i++)
    {
        long long price_level = sellBook_it->first;
        OrderList * list = sellBook_it->second;
        size_t order_count = list->size();
        size_t sum_qty = 0;
        auto temp = list->begin();
        for(size_t j=0; j<order_count; j++)
        {
            sum_qty += (*temp)->get_shares();
            temp++;
        }
        
        //prepare for printing price
        long long dollars = price_level / 100;
        long long cents = price_level % 100;
        
        //for each price level, prints <price> <total_remaining_qty> <active_order_count>
        std::cout << "ASK " << dollars << "." << std::setw(2) << std::setfill('0') << cents << " " << sum_qty << " " << order_count << std::endl;
        sellBook_it++;
    }
    //lists up to depth from highest to lowest BUY/BID price levels
    size_t buyDepth = (buyBook.size() < depth)? buyBook.size() : depth;
    typename BuyBTree::const_iterator buyBook_it = buyBook.begin();
    for(size_t i=0; i<buyDepth; i++)
    {
        long long price_level = buyBook_it->first;
        OrderList * list = buyBook_it->second;
        size_t order_count = list->size();
        size_t sum_qty = 0;
        auto temp = list->begin();
        for(size_t j=0; j<order_count; j++)
        {
            sum_qty += (*temp)->get_shares();
            temp++;
        }
        
        //prepare for printing price
        long long dollars = price_level / 100;
        long long cents = price_level % 100;
        
        //for each price level, prints <price> <total_remaining_qty> <active_order_count>
        std::cout << "BID " << dollars << "." << std::setw(2) << std::setfill('0') << cents << " " << sum_qty << " " << order_count << std::endl;
        buyBook_it++;
    }
    std::cout << "END" << std::endl;
    
    return;
    /* Post-condition of bookPrint():
     1)lists up to depth SELL/ASK price levels from lowest to highest, then up to depth BUY/BID price levels from highest to lowest
     - print for each price level
     - of sellTree: ASK <price> <total_remaining_qty> <active_order_count>
     - of buyTree: BID <price> <total_remaining_qty> <active_order_count>
     - print "END" in last line
     */
}

template <typename Traits>
void stock_book<Traits>::historyPrint(const std::string& user, size_t n) const
{
    //Pre-condition: depth is a positive integer
    assert(n > 0);
    
    //using userHistoryMap, retrieve user's history list (a TailForwardList or vector) with user's name
    auto userHistoryMap_it = userHistoryMap.find(user);
    if(userHistoryMap_it != userHistoryMap.end()) //if found
    {
        //using iterator of userHistory, print while iterates forward for the newest nth events in user's history
        auto userHistory = userHistoryMap_it->second;
        
        auto it = userHistory->begin();
        
        if(userHistory->size() > n) //omit this if size() <= n, and start printing from begin()
        {
            //move it forward by (size - n) steps before printing so that it prints the lastest n event
#if defined(STOCK_BOOK_FORWARD)
            for(size_t i = 0; i < userHistory->size() - n; i++)
            {
                ++it;
            }
#else
            it += (userHistory->size() - n);
#endif
        }
        
        while((it != userHistory->end()) && (n > 0))
        {
            Order* temp = it->first;
            if(it->second.action == 'b')
            {
                long long price = temp->get_price();
                
                if(price != 0)
                {
                    //prepare for printing price
                    long long dollars = price / 100;
                    long long cents = price % 100;
                    
                    //print #<n> PLACE <id> BUY <qty> <price>
                    std::cout << "#" << it->second.num << " PLACE " << temp->get_id() << " BUY " << temp->get_shares() << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
                }
                else
                {
                    //print #<n> PLACE <id> BUY <qty> MKT
                    std::cout << "#" << it->second.num << " PLACE " << temp->get_id() << " BUY " << temp->get_shares() << " MKT" << std::endl;
                }
            }
            else if(it->second.action == 's')
            {
                long long price = temp->get_price();
                
                if(price != 0)
                {
                    //prepare for printing price
                    long long dollars = price / 100;
                    long long cents = price % 100;
                    
                    //print #<n> PLACE <id> SELL <qty> <price>
                    std::cout << "#" << it->second.num << " PLACE " << temp->get_id() << " SELL " << temp->get_shares() << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
                }
                else
                {
                    //print #<n> PLACE <id> SELL <qty> MKT
                    std::cout << "#" << it->second.num << " PLACE " << temp->get_id() << " SELL " << temp->get_shares() << " MKT" << std::endl;
                }
            }
            else if(it->second.action == 'f')
            {
                long long trade_price = temp->get_price();
                
                //prepare for printing price
                long long dollars = trade_price / 100;
                long long cents = trade_price % 100;
                
                //print #<n> FILL <id> <fill_qty> <trade_price>
                std::cout << "#" << it->second.num << " FILL " << temp->get_id() << " " << temp->get_shares() << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
            }
            else if(it->second.action == 'u')
            {
                //print #<n> UNFILLED <id> <qty>
                std::cout << "#" << it->second.num << " UNFILLED " << temp->get_id() << " " << temp->get_shares() << std::endl;
            }
            else if(it->second.action == 'c')
            {
                //print #<n> CANCEL <id> <qty>
                std::cout << "#" << it->second.num << " CANCEL " << temp->get_id() << " " << temp->get_shares() << std::endl;
            }
            ++it;
            --n;
        }
    }
    //if not found, history doesn't exists, print "END"
    std::cout << "END" << std::endl;
    
    return;
    /* Post-condition of bookPrint(user, n):
     1) using userHistoryMap, retrieve user's history list (TailForwardList) with user's name
     - if not found, history doesn't exists, print "END"
     2) using forward iterator of TailForwardList, print while iterates forward for nth events in user's history
     - print templates:
     - #<n> PLACE <id> BUY <qty> <price> //'b'
     - #<n> PLACE <id> SELL <qty> <price> //'s'
     - #<n> PLACE <id> BUY <qty> MKT //second == 'b' && price == 0
     - #<n> PLACE <id> SELL <qty> MKT //second == 's' && price == 0
     - #<n> CANCEL <id> <qty> //‘c’
     - #<n> FILL <id> <fill_qty> <trade_price> //'f'
     - #<n> UNFILLED <id> <qty> //'u'
     - print "END" in last line
     */
}

template <typename Traits>
void stock_book<Traits>::historyPrint(const std::string& user) const
{
    //using userHistoryMap, retrieve user's history list (TailForwardList) with user's name
    auto userHistoryMap_it = userHistoryMap.find(user);
    if(userHistoryMap_it != userHistoryMap.end()) //if found
    {
        //using iterator of userHistory, print while iterates through user's history
        auto userHistory = userHistoryMap_it->second;
        
        for(auto it = userHistory->begin(); it != userHistory->end(); ++it)
        {
            Order* temp = it->first;
            if(it->second.action == 'b')
            {
                long long price = temp->get_price();
                
                if(price != 0)
                {
                    //prepare for printing price
                    long long dollars = price / 100;
                    long long cents = price % 100;
                    
                    //print #<n> PLACE <id> BUY <qty> <price>
                    std::cout << "#" << it->second.num << " PLACE " << temp->get_id() << " BUY " << temp->get_shares() << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
                }
                else
                {
                    //print #<n> PLACE <id> BUY <qty> MKT
                    std::cout << "#" << it->second.num << " PLACE " << temp->get_id() << " BUY " << temp->get_shares() << " MKT" << std::endl;
                }
            }
            else if(it->second.action == 's')
            {
                long long price = temp->get_price();
                
                if(price != 0)
                {
                    //prepare for printing price
                    long long dollars = price / 100;
                    long long cents = price % 100;
                    
                    //print #<n> PLACE <id> SELL <qty> <price>
                    std::cout << "#" << it->second.num << " PLACE " << temp->get_id() << " SELL " << temp->get_shares() << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
                }
                else
                {
                    //print #<n> PLACE <id> SELL <qty> MKT
                    std::cout << "#" << it->second.num << " PLACE " << temp->get_id() << " SELL " << temp->get_shares() << " MKT" << std::endl;
                }
            }
            else if(it->second.action == 'f')
            {
                long long trade_price = temp->get_price();
                
                //prepare for printing price
                long long dollars = trade_price / 100;
                long long cents = trade_price % 100;
                
                //print #<n> FILL <id> <fill_qty> <trade_price>
                std::cout << "#" << it->second.num << " FILL " << temp->get_id() << " " << temp->get_shares() << " " << dollars << "." << std::setw(2) << std::setfill('0') << cents << std::endl;
            }
            else if(it->second.action == 'u')
            {
                //print #<n> UNFILLED <id> <qty>
                std::cout << "#" << it->second.num << " UNFILLED " << temp->get_id() << " " << temp->get_shares() << std::endl;
            }
            else if(it->second.action == 'c')
            {
                //print #<n> CANCEL <id> <qty>
                std::cout << "#" << it->second.num << " CANCEL " << temp->get_id() << " " << temp->get_shares() << std::endl;
            }
        }
    }
    //if not found, history doesn't exists, print "END"
    std::cout << "END" << std::endl;
    
    return;
    /* Post-condition of bookPrint(user, n):
     1) using userHistoryMap, retrieve user's history list (TailForwardList) with user's name
     - if not found, history doesn't exists, print "END"
     2) using forward iterator of TailForwardList, print while iterates forward till end of user's history
     - print templates:
     - #<n> PLACE <id> BUY <qty> <price> //'b'
     - #<n> PLACE <id> SELL <qty> <price> //'s'
     - #<n> PLACE <id> BUY <qty> MKT //second == 'b' && price == 0
     - #<n> PLACE <id> SELL <qty> MKT //second == 's' && price == 0
     - #<n> CANCEL <id> <qty> //‘c’
     - #<n> FILL <id> <fill_qty> <trade_price> //'f'
     - #<n> UNFILLED <id> <qty> //'u'
     - print "END" in last line
     */
}

template <typename ForwardList>
void TailForwardList<ForwardList>::push_front(const std::pair<Order*, historyTag>& val)
{
    list.push_front(val);
    ++count;
    if (!has_last)
    {
        last = list.begin();
        has_last = true;
    }
}

template <typename ForwardList>
void TailForwardList<ForwardList>::push_back(const std::pair<Order*, historyTag>& val) //O(1) with a tail pointer
{
    if (!has_last)
    {
        list.push_front(val);
        last = list.begin();
        has_last = true;
    }
    else
    {
        last = list.insert_after(last, val);
    }
    ++count;
}

template <typename ForwardList>
typename TailForwardList<ForwardList>::iterator TailForwardList<ForwardList>::begin()
{
    return list.begin();
}

template <typename ForwardList>
typename TailForwardList<ForwardList>::iterator TailForwardList<ForwardList>::end()
{
    return list.end();
}

template <typename ForwardList>
typename TailForwardList<ForwardList>::const_iterator TailForwardList<ForwardList>::begin() const
{
    return list.begin();
}

template <typename ForwardList>
typename TailForwardList<ForwardList>::const_iterator TailForwardList<ForwardList>::end() const
{
    return list.end();
}

template <typename ForwardList>
bool TailForwardList<ForwardList>::empty() const
{
    return list.empty();
}

template <typename ForwardList>
size_t TailForwardList<ForwardList>::size() const
{
    return count;
}

}


#endif /* stock_book_h */
