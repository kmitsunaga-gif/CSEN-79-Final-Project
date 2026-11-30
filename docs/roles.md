# Roles & Tasks

## Isha Goyalia
### Structures Lead
Responsibility: sets the template interface and the counter conventions, reviews every structure. 

Data Structure Implemented: Map (with an AVL tree under the hood, as well as a BST to demonstrate an alternative, less efficient path).

The Map is used to: track bid and ask price levels, cancel orders by their id, and keep track of user histories.

## Emily Chen
### App lead
Responsibility: command parser, matching or delivery logic, the swap flag. 

Data Structure Implemented: Doubly Linked List 

The Doubly Linked List is used to keep track of a queue of all the orders at the same price level, oldest first

## Kimi Mitsunaga
### Benchmark lead
Responsibility: workload generator, timing harness, plots. 

Data Structure Implemented: Vector

The Vector is used to store a trade log. A single trade log keeps track of a single user's transactions, and is kept in a map with the user's id so that any given user's history can be retrieved.

## Joseph Gutierrez
### Quality lead
Responsibility: test suite, sanitizer runs, README, demo script. 