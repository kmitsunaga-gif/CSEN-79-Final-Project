Kimi

  I took care of the handmade vector data structure, the bench.h file, etc blah blah placeholder words

# Joseph

## Quality Lead

My contributions were the testcases, sanitizer tests, making the workloads, swap logic for the live swap, app tests, and the readme. The test cases that I created for the structures were: edge cases, one element, duplicates, removing the first, last and only element. I also made sure the AVl stays balanced, and the lists links are checked forwards and backwards after every change. For the Order Book I created tests such as if two sellers want to sell at the same time, and to test that trades happen at the resting price. For the program as a whole it was tested against a stress test of 20k random commands against a simple model. I also wrote the shell script that generates every benchmark workload from a fixed seed (42) and records each file with its checksum, so all of our measurements can be reproduced. I then also wrote the readme which lays out the strucutre our our project and what it includes.
Emily

# Isha Goyalia

## Structures Lead

Over the course of this project, I worked on creating the custom map structure. Initially, I was implementing the map as a Binary Search Tree. However, I quickly realized that this would be inefficient due to the possibility for the BST to develop a long chain and degrade to the performance of a linked list (O(n)). Therefore, I chose to implement the map as an AVL tree and I kept my BST as the swappable implementation. In addition to implementing this, I helped debug the main.cpp and stock_book.h files (which link everything together). I also implemented a second swap, using STL’s hash map in place of our map to store the ID’s meant to be canceled. Finally, I assisted with debugging bench.cpp and synthesizing our work into the presentation.
