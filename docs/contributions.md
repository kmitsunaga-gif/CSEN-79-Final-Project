# Kimi Mitsunaga
## Bench Lead

I took care of the handmade vector data structure, workload generator, timing harness, implementing the bench.cpp file , generating the data, generating the plots from the data, made practice questions, create presentation slides, timeline management, took care of the metrics, and slayed the Loch Ness monster. Originally the goal was to implement a Queue for the history logs of recording the actions of each user. A queue data structure which I had coded in it's entirety, but when we saw that traversing it would be a pain, it was sadly put to the side and I focused on the vector's dynamic array functionality.

# Joseph Gutierrez

## Quality Lead

My contributions were the testcases, sanitizer tests, making the workloads, swap logic for the live swap, app tests, and the readme. The test cases that I created for the structures were: edge cases, one element, duplicates, removing the first, last and only element. I also made sure the AVl stays balanced, and the lists links are checked forwards and backwards after every change. For the Order Book I created tests such as if two sellers want to sell at the same time, and to test that trades happen at the resting price. For the program as a whole it was tested against a stress test of 20k random commands against a simple model. I also wrote the shell script that generates every benchmark workload from a fixed seed (42) and records each file with its checksum, so all of our measurements can be reproduced. I then also wrote the readme which lays out the strucutre our our project and what it includes.

# Nuo Chen - Emily 

## App Lead

I authored the initial working implementation of main.cpp (handling command parsing from files or standard input), order.h (defining the order representation), and stock_book.h (implementing core book operations and connecting main.cpp with order.h). I also designed and refined the templated doubly_linked_list.h container used by the order book, and built bench_dll_csv.cpp to benchmark it against std::list and a tail-tracked std::forward_list, updating CMakeLists.txt, Makefile, and make_plots.py to support data collection and visualization. I also implemented a memory leak checker (using Valgrind for linux and Darwin for MacOS) to ensure all heap-allocated memory are properly freed without leaks or invalid accesses. 

# Isha Goyalia

## Structures Lead

Over the course of this project, I worked on creating the custom map structure. Initially, I was implementing the map as a Binary Search Tree. However, I quickly realized that this would be inefficient due to the possibility for the BST to develop a long chain and degrade to the performance of a linked list (O(n)). Therefore, I chose to implement the map as an AVL tree and I kept my BST as the swappable implementation. In addition to implementing this, I helped debug the main.cpp and stock_book.h files (which link everything together). I also implemented a second swap, using STL’s hash map in place of our map to store the ID’s meant to be canceled. Finally, I assisted with debugging bench.cpp and synthesizing our work into the presentation.
