//
//  order.h
//  CSEN79_StockBook_Project
//
//  Created by Emily Chen on 2026/11/18.
//

#ifndef order_h
#define order_h

#include <cstddef>
#include <iostream>
#include <string>
#include <cassert>
#include <iomanip> //for std::setw() and std::setfill() for printing the prices

namespace CSEN79_StockBook_team7
{

//each Order object represents a single limit/market order(with its id, price, and share quantity)

class Order
{
public:
    typedef size_t id_type;
    typedef size_t size_type;
    
    //constructor
    Order(id_type init_id, long long init_price, size_type init_shares, std::string init_user);
    //copy constructor
    Order(const Order& s);
    
    //accessors
    id_type get_id() const;
    long long get_price() const;
    size_type get_shares() const;
    std::string get_user() const;
    bool isFilled() const;
    
    //mutators for partial/full fills
    void setShares(size_type s);
    size_type reduceShares(size_type filled);

    //useful for debugging / logging
    friend std::ostream& operator<<(std::ostream& os, const Order& order);

private:
    id_type id;
    long long price;
    size_type shares;
    std::string user;
};

inline Order::Order(id_type init_id, long long init_price, size_type init_shares, std::string init_user)
{
    //Precondition: price must be a positive double stored as long long (price = 0.00 for market orders), shares must be a positive integer, user name not empty
    assert((init_price >= 0) && (init_shares > 0) && (!init_user.empty()));
    
    id = init_id;
    price = init_price;
    shares = init_shares;
    user = init_user;
}

inline Order::Order(const Order& s)
{
    id = s.get_id();
    price = s.get_price();
    shares = s.get_shares();
    user = s.get_user();
}

inline Order::id_type Order::get_id() const
{
    return id;
}

inline long long Order::get_price() const
{
    return price;
}

inline Order::size_type Order::get_shares() const
{
    return shares;
}

inline std::string Order::get_user() const
{
    return user;
}

inline void Order::setShares(Order::size_type s)
{
    shares = s;
}

inline Order::size_type Order::reduceShares(Order::size_type filled)
{
    //Precondition: filled is valid as a positive number
    assert(filled > 0);
    
    if (filled > shares) //if filled is larger than the shares of this order
    {
        //set shares of this order as 0
        size_type unfilled = filled - shares;
        shares = 0;
        return unfilled; //returns the unfilled share quantity by this order (unfilled/resting)
    }
    else
    {
        //updates share
        shares -= filled;
        return 0;
    }
    //Postcondition: returns the unfilled/resting share quantity after reducing filled shares from this order;
    // returns 0 if this order's shares satisfies the reduced amount (>=);
    // otherwise, returns the remaining unfilled share.
}

inline bool Order::isFilled() const
{
    //return true if this order is filled
    return (shares == 0);
}

inline std::ostream& operator<<(std::ostream& os, const Order& order)
{
    long long dollars = order.price / 100;
    long long cents = order.price % 100;
    
    char prevFill = os.fill();
    //order details for logs/debugging (e.g., name [ID=1 @ $100.00 x 50]).
    os << order.user << " [ID=" << order.id << " @ $" << dollars << "." << std::setw(2) << std::setfill('0') << cents << " x " << order.shares << "]";
    os.fill(prevFill);
    return os;
}

}
#endif /* order_h */
