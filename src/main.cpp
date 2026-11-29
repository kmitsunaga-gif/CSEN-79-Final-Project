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
bool readPositive(std::istream& iss, size_t& value);
bool extraTokens(std::istream& iss);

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
        
        if (cmd[0] == '#') //comment line: skip, not numbered
        {
            continue;
        }
        ++command_num; //every other line is a numbered command, even if it is an error
        
        if (cmd == "BUY")
        {
            std::string user, priceToken;
            Order::id_type id;
            Order::size_type qty;
            
            //(iss >> dataType) checks if input data type matches as declared
            //check pre-conditions to call buyLimit(): id and qty are positive integers; price is a positive long long
            if ((iss >> user) && readPositive(iss, id) && readPositive(iss, qty) && (iss >> priceToken) && !extraTokens(iss))
            {
                auto [validPrice, price] = parsePriceToCents(priceToken);
                if((validPrice) && (price > 0))//if price is a positive long long
                {
                    book.buyLimit(user, id, qty, price, command_num); //BUY <user> <id> <qty> <price>
                }
                else
                {
                    std::cout << "ERROR bad command\n"; //cerr ensures printing error message
                }
            }
            else
            {
                std::cout << "ERROR bad command\n"; //cerr ensures printing error message
            }
        }
        else if (cmd == "SELL")
        {
            std::string user, priceToken;
            Order::id_type id;
            Order::size_type qty;
            
            //(iss >> dataType) checks if input data type matches as declared
            //check pre-conditions to call sellLimit(): id and qty are positive integers; price is a positive long long
            if ((iss >> user) && readPositive(iss, id) && readPositive(iss, qty) && (iss >> priceToken) && !extraTokens(iss))
            {
                auto [validPrice, price] = parsePriceToCents(priceToken);
                if((validPrice) && (price > 0))//if price is a positive long long
                {
                    book.sellLimit(user, id, qty, price, command_num); //SELL <user> <id> <qty> <price>
                }
                else
                {
                    std::cout << "ERROR bad command\n"; //cerr ensures printing error message
                }
            }
            else
            {
                std::cout << "ERROR bad command\n";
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
                if ((iss >> user) && readPositive(iss, id) && readPositive(iss, qty) && !extraTokens(iss))
                {
                    book.buyMarket(user, id, qty, command_num); //MARKET BUY <user> <id> <qty>
                }
                else
                {
                    std::cout << "ERROR bad command\n";
                }
            }
            else if (cmd == "SELL")
            {
                //(iss >> dataType) checks if input data type matches as declared
                //check pre-conditions to call sellMarket(): id and qty are positive integers
                if ((iss >> user) && readPositive(iss, id) && readPositive(iss, qty) && !extraTokens(iss))
                {
                    book.sellMarket(user, id, qty, command_num); //MARKET SELL <user> <id> <qty>
                }
                else
                {
                    std::cout << "ERROR bad command\n";
                }
            }
            else
            {
                std::cout << "ERROR bad command\n";
            }
        }
        else if (cmd == "CANCEL")
        {
            //(iss >> dataType) checks if input data type matches as declared
            //check pre-conditions to call cancelOrder(): id is a positive integer
            Order::id_type id;
            if(readPositive(iss, id) && !extraTokens(iss))
            {
                book.cancelOrder(id, command_num); //CANCEL <id>
            }
            else
            {
                std::cout << "ERROR bad command\n";
            }
        }
        else if (cmd == "BOOK") //BOOK [depth]
        {
            size_t depth = 5; //depth = 5 if no depth is entered
            iss >> std::ws; //skip the spaces after BOOK
            if(!iss.eof() && (!readPositive(iss, depth) || extraTokens(iss))) //a depth was entered, but it is not a positive integer
            {
                std::cout << "ERROR bad command\n";
            }
            else
            {
                //satisfies pre-conditions to call bookPrint(): depth is a positive integer
                book.bookPrint(depth);
            }
        }
        else if(cmd == "HISTORY")
        {
            std::string user;
            if((iss >> user)) //HISTORY <user> [n]
            {
                size_t n;
                iss >> std::ws; //skip the spaces after the user
                if(iss.eof()) //no n entered: print the whole history
                {
                    book.historyPrint(user);
                }
                else if(readPositive(iss, n)) //check pre-conditions to call historyPrint(): n is a positive integer
                {
                    if(!extraTokens(iss))
                        book.historyPrint(user, n);
                }
                else
                {
                    std::cout << "ERROR bad command\n";
                }
            }
            else
            {
                std::cout << "ERROR bad command\n";
                
            }
        }
        else if(cmd == "STATS")
        {
            if (extraTokens(iss))
            {
                std::cout << "ERROR bad command\n";
            }
            else
            {
                statsOut << "STATS commands " << command_num << '\n';
                book.statsPrint(statsOut);
            }
        }
        else
        {
            std::cout << "ERROR unknown command\n";
        }
    }
    return 0;
}

bool extraTokens(std::istream& iss) { 
    std::string x; return static_cast<bool>(iss >> x); 
}
    

int main(int argc, const char * argv[])
{
    std::string impl = "main"; //default: hand-built structures
    const char* fileName = nullptr; //no file given: read standard input
    bool quiet = false; //--quiet: print only STATS lines

    //1. read the command-line arguments
    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--quiet")
        {
            quiet = true;
        }
        else if (arg.rfind("--impl=", 0) == 0) //arg starts with --impl=
        {
            impl = arg.substr(7); //the part after "--impl=" (7 characters)
        }
        else
        {
            if (arg.rfind("--", 0) == 0) {
                std::cout << "ERROR bad command\n";
                return 1;
            }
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
    if (quiet)
    {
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
    else if (impl == "bst")
    {
        return run<BstTraits>(*input, statsOut);       //same as main, but price levels are an unbalanced BST
    }
    std::cerr << "Error: --impl must be main, alt or bst\n";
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
// std::pair<bool, long long> parsePriceToCents(const std::string& priceToken)
// {
//     if (priceToken.empty() || priceToken == ".") //invalid if empty or dot-only token
//     {
//         return {false, 0};
//     }
    
//     auto dotIt = priceToken.end(); //track position of dot
//     for (auto it = priceToken.begin(); it != priceToken.end(); ++it)
//     {
//         if (*it == '.')
//         {
//             if (dotIt != priceToken.end()) //invalid if more than one dot
//             {
//                 return {false, 0};
//             }
//             dotIt = it;
//         }
//         else if (!std::isdigit(static_cast<unsigned char>(*it))) //invalid if any char in priceToken is not '0'..'9'
//         {
//             return {false, 0};
//         }
//     }
    
//     if (dotIt == priceToken.end()) //invalid if no dot (price entered should end with .00 if there is no decimal part)
//     {
//         return {false, 0};
//     }
    
//     //split into whole and fraction
//     std::string whole(priceToken.begin(), dotIt);
//     std::string frac(dotIt + 1, priceToken.end());
    
//     if ((frac.size() != 2) || (whole.size() == 0)) //invalid if no integer part or decimal part not exactly two digits
//     {
//         return {false, 0};
//     }
    
//     //convert whole (string) to dollars (long long)
//     long long dollars = 0;
//     try
//     {
//         dollars = std::stoll(whole);
//     }
//     catch (const std::out_of_range&)
//     {
//         return {false, 0};
//     }
    
//     //convert frac (string) to cents (long long)
//     long long cents = (frac[0] - '0') * 10 + (frac[1] - '0');
    
//     // Guard against overflow when converting dollars * 100 + cents
//     if (dollars > (LLONG_MAX - cents) / 100)
//     {
//         return {false, 0};
//     }
    
//     return {true, dollars * 100 + cents};
// }

std::pair<bool, long long> parsePriceToCents(const std::string& s)
{
    std::size_t dot = s.find('.');
    std::string whole = s.substr(0, dot);
    std::string frac = (dot == std::string::npos) ? "" : s.substr(dot + 1);
    if (whole.empty() || frac.size() > 2) return {false, 0};
    if (dot != std::string::npos && frac.empty()) return {false, 0};    // "50." is invalid
    for (char c : whole) if (!std::isdigit(static_cast<unsigned char>(c))) return {false, 0};
    for (char c : frac)  if (!std::isdigit(static_cast<unsigned char>(c))) return {false, 0};
    while (frac.size() < 2) frac += '0';                                 // "1" -> "10"

    long long dollars = 0;
    try { dollars = std::stoll(whole); }
    catch (const std::out_of_range&) { return {false, 0}; }
    long long cents = (frac[0] - '0') * 10 + (frac[1] - '0');
    if (dollars > (LLONG_MAX - cents) / 100) return {false, 0};
    return {true, dollars * 100 + cents};
}

/*readPositive() is a helper function that
 - reads the next word from iss and stores it in value as a size_t
 - returns true if the word is a valid positive whole number, false otherwise
 - invalid if:
 1) no word left to read (missing argument)
 2) any char in the word is not '0'..'9' (rejects "-5", "abc", "1.5")
 3) the number is too large to store in size_t
 4) the number is 0
 - reads the word as text first, so a negative number is rejected instead of wrapping around to a huge size_t
 */
bool readPositive(std::istream& iss, size_t& value)
{
    std::string word;
    if (!(iss >> word)) //nothing left to read
    {
        return false;
    }
    for (char c : word)
    {
        if (!std::isdigit(static_cast<unsigned char>(c))) //rejects "-5", "abc", "1.5"
        {
            return false;
        }
    }
    try
    {
        value = std::stoull(word); //text to number
    }
    catch (const std::out_of_range&) //too large to store
    {
        return false;
    }
    return value > 0; //rejects 0
}
