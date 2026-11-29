//
//  main.cpp
//  CSEN79_StockBook_Project
//
//  Created by Emily Chen on 2026/11/18.
//

#include "order.h"
#include "stock_book.h"

#include <iostream>
#include <sstream>
#include <fstream> //for file (read & write) operations
#include <cstddef>
#include <string>
#include <utility> //for std::pair
#include <cctype> //for std::isdigit
#include <climits> //for std::out_of_range
#include <stdexcept> //for LLONG_MAX

using namespace CSEN79_StockBook_team7;

std::pair<bool, long long> parsePriceToCents(const std::string& priceToken);

template <typename Traits>
int run(std::istream& input, std::ostream& statsOut) {
    stock_book<Traits> book; //the order book, built from Traits' structures
    //general logic to read and execute commands
    std::string line;
    size_t command_num = 0;
    while (std::getline(input, line)) //read by line
    {
        std::istringstream iss(line); //splits text at whitespace while converting it to given data type
        std::string cmd;
        
        if (!(iss >> cmd)) //(iss >> cmd) returns false only when the line is empty (because cmd is string, no type mismatch issues)
        {
            continue; //read the next line
        }
        
        if (cmd == "BUY")
        {
            std::string user, priceToken;
            Order::id_type id;
            Order::size_type qty;
            
            //(iss >> dataType) checks if input data type matches as declared
            //check pre-conditions to call buyLimit(): id and qty are positive integers; price is a positive long long
            if ((iss >> user) && (iss >> id) && (iss >> qty) && (iss >> priceToken) && (id > 0) && (qty > 0))
            {
                auto [validPrice, price] = parsePriceToCents(priceToken);
                if((validPrice) && (price > 0))//if price is a positive long long
                {
                    ++command_num;
                    book.buyLimit(user, id, qty, price, command_num); //BUY <user> <id> <qty> <price>
                }
                else
                {
                    std::cerr << "Error: price entered should be positive, and end with .00 if there is no decimal part.\n"; //cerr ensures printing error message
                }
            }
            else
            {
                std::cerr << "Error: invalid item(s) in command given. Command template: BUY <user> <id> <qty> <price>\n"; //cerr ensures printing error message
            }
        }
        else if (cmd == "SELL")
        {
            std::string user, priceToken;
            Order::id_type id;
            Order::size_type qty;
            
            //(iss >> dataType) checks if input data type matches as declared
            //check pre-conditions to call sellLimit(): id and qty are positive integers; price is a positive long long
            if ((iss >> user) && (iss >> id) && (iss >> qty) && (iss >> priceToken) && (id > 0) && (qty > 0))
            {
                auto [validPrice, price] = parsePriceToCents(priceToken);
                if((validPrice) && (price > 0))//if price is a positive long long
                {
                    ++command_num;
                    book.sellLimit(user, id, qty, price, command_num); //SELL <user> <id> <qty> <price>
                }
                else
                {
                    std::cerr << "Error: price entered should be positive, and end with .00 if there is no decimal part.\n"; //cerr ensures printing error message
                }
            }
            else
            {
                std::cerr << "Error: invalid item(s) in command given. Command template: SELL <user> <id> <qty> <price>\n";
            }
        }
        else if (cmd == "MARKET")
        {
            iss >> cmd;
            
            std::string user;
            Order::id_type id;
            Order::size_type qty;
            
            //(iss >> dataType) checks if input data type matches as declared
            //check pre-conditions to call buyMarket(): id and qty are positive integers
            if (cmd == "BUY")
            {
                if ((iss >> user) && (iss >> id) && (iss >> qty) && (id > 0) && (qty > 0))
                {
                    ++command_num;
                    book.buyMarket(user, id, qty, command_num); //MARKET BUY <user> <id> <qty>
                }
                else
                {
                    std::cerr << "Error: invalid item(s) in command given. Command template: MARKET BUY <user> <id> <qty>\n";
                }
            }
            else if (cmd == "SELL")
            {
                //(iss >> dataType) checks if input data type matches as declared
                //check pre-conditions to call sellMarket(): id and qty are positive integers
                if ((iss >> user) && (iss >> id) && (iss >> qty) && (id > 0) && (qty > 0))
                {
                    ++command_num;
                    book.sellMarket(user, id, qty, command_num); //MARKET SELL <user> <id> <qty>
                }
                else
                {
                    std::cerr << "Error: invalid item(s) in command given. Command template: MARKET SELL <user> <id> <qty>\n";
                }
            }
            else
            {
                std::cerr << "Error: invalid item(s) in command given. Command template: MARKET BUY/SELL <user> <id> <qty>\n";
            }
        }
        else if (cmd == "CANCEL")
        {
            //(iss >> dataType) checks if input data type matches as declared
            //check pre-conditions to call cancelOrder(): id is a positive integer
            Order::id_type id;
            if((iss >> id) && (id > 0))
            {
                ++command_num;
                book.cancelOrder(id, command_num); //CANCEL <id>
            }
            else
            {
                std::cerr << "Error: invalid item(s) in command given. Command template: CANCEL <id>\n";
            }
        }
        else if (cmd == "BOOK") //BOOK [depth]
        {
            ++command_num;
            size_t depth = 5;
            iss >> depth; //depth = 5 if depth entered is a non-negative integer
            //satisfies pre-conditions to call bookPrint(): depth is a positive integer
            book.bookPrint(depth);
        }
        else if(cmd == "HISTORY")
        {
            std::string user;
            if((iss >> user)) //HISTORY <user> [n]
            {
                ++command_num;
                size_t n;
                if(iss >> n) //check pre-conditions to call historyPrint(): n is a positive integer
                {
                    if(n > 0)
                    {
                        book.historyPrint(user, n);
                    }
                    else
                    {
                        std::cerr << "Error: n should be positive.\n";
                    }
                }
                else
                {
                    book.historyPrint(user);
                }
            }
            else
            {
                std::cerr << "Error: invalid item(s) in command given. Command template: HISTORY <user> [n]\n";
            }
        }
        else if(cmd == "STATS")
        {
            ++command_num;
            statsOut << "STATS commands " << command_num << '\n';
        }
        else
        {
            std::cout << "Unknown command: " << cmd << '\n';
        }
    }
    return 0;
}
    

int main(int argc, const char * argv[])
{
    std::string impl = "main"; //default: hand-built structures
    const char* fileName = nullptr; //no file given: read standard input

    bool quiet = false;
    //1. read the command-line arguments
    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--quiet")
        {
            quiet = true;
        }
        else if (arg.rfind("--impl=", 0) == 0){ //arg starts with --impl=
            impl = arg.substr(7); //the part after "--impl=" (7 characters)
        } else {
            fileName = argv[i]; //anything else is the command file
        }
            
    }

    //2. open the file (same as before)
    std::ifstream fileStream;
    std::istream* input = &std::cin;
    if (fileName != nullptr)
    {
        fileStream.open(fileName);
        if (!fileStream)
        {
            std::cerr << "Error: Could not open file '" << fileName << "'.\n";
            return 1;
        }
        input = &fileStream;
    }

    std::ostream statsOut(std::cout.rdbuf()); //second pipe to the screen, for STATS
    if (quiet){
        std::cout.rdbuf(nullptr); //disconnect cout: all normal output is dropped
    }
    //3. run the book with the chosen structures
    if (impl == "main")
    {
        return run<HandBuiltTraits>(*input, statsOut); //AvlMap, doubly_linked_list, vector
    }
    else if (impl == "alt")
    {
        return run<StdTraits>(*input, statsOut); //std::map, std::list, std::vector
    }
    std::cerr << "Error: --impl must be main or alt\n";
    return 1;
}

/*parsePriceToCents() is a helper function that
 - returns a pair <bool, long long>, where first indicates whether the input is valid and second holds the converted price in cents
 - invalid if:
 1) empty or dot-only token
 2) more than one dot
 3) any char in priceToken is not '0'..'9'
 4) no dot (price entered should end with .00 if there is no decimal part)
 5) no integer part or decimal part not exactly two digits
 - parses a string priceToken into whole cents (long long) without using floating-point arithmetic
 */
std::pair<bool, long long> parsePriceToCents(const std::string& priceToken)
{
    if (priceToken.empty() || priceToken == ".") //invalid if empty or dot-only token
    {
        return {false, 0};
    }
    
    auto dotIt = priceToken.end(); //track position of dot
    for (auto it = priceToken.begin(); it != priceToken.end(); ++it)
    {
        if (*it == '.')
        {
            if (dotIt != priceToken.end()) //invalid if more than one dot
            {
                return {false, 0};
            }
            dotIt = it;
        }
        else if (!std::isdigit(static_cast<unsigned char>(*it))) //invalid if any char in priceToken is not '0'..'9'
        {
            return {false, 0};
        }
    }
    
    if (dotIt == priceToken.end()) //invalid if no dot (price entered should end with .00 if there is no decimal part)
    {
        return {false, 0};
    }
    
    //split into whole and fraction
    std::string whole(priceToken.begin(), dotIt);
    std::string frac(dotIt + 1, priceToken.end());
    
    if ((frac.size() != 2) || (whole.size() == 0)) //invalid if no integer part or decimal part not exactly two digits
    {
        return {false, 0};
    }
    
    //convert whole (string) to dollars (long long)
    long long dollars = 0;
    try
    {
        dollars = std::stoll(whole);
    }
    catch (const std::out_of_range&)
    {
        return {false, 0};
    }
    
    //convert frac (string) to cents (long long)
    long long cents = (frac[0] - '0') * 10 + (frac[1] - '0');
    
    // Guard against overflow when converting dollars * 100 + cents
    if (dollars > (LLONG_MAX - cents) / 100)
    {
        return {false, 0};
    }
    
    return {true, dollars * 100 + cents};
}
