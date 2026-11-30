
Graph for Metric 1
<img width="858" height="327" alt="Screenshot 2026-11-30 at 3 35 37 PM" src="https://github.com/user-attachments/assets/4527dc3f-ae43-4be7-a6c0-2f151eb374e5" />

Graph for Metric 2
<img width="764" height="483" alt="Screenshot 2026-11-30 at 3 34 58 PM" src="https://github.com/user-attachments/assets/8487dcfd-2f69-4fd4-82d1-ad9dfc14f03a" />

Graph for Metric 3
<img width="863" height="359" alt="Screenshot 2026-11-30 at 3 35 51 PM" src="https://github.com/user-attachments/assets/e304b6d9-6a29-4350-ae34-dda3da4768c8" />

  -) Graph shows all four data structures on the same workload at 100,000 commands, as time per command.
  -) shorter bar = faster on commands


Graph for Metric 4
<img width="858" height="396" alt="Screenshot 2026-11-30 at 3 36 41 PM" src="https://github.com/user-attachments/assets/cfe685d9-eac7-4e16-971d-4cd0be1dcb43" />

  -) Graph shows W2 with only handmade AVL vs. bst.
  -) The left panel is time, and the right panel is comparisons, the titles give the gap at 100,000 commands.
  -) W2 is the input built to enact the worst case of a bst. Our AVL tree's rotations keep it fast, about 9,700 rotations on W2 at 100K, which is the cost of staying balanced.
      Aka BST = bad here, we like AVL tree because fast, why fast? Because of rotations, and constent balacnign of tree, yay! 
      Rotations ensure that AVL has no lopsided chains, and traversing stays efficient @ O( log(n) )

Graph for Metric 5
<img width="864" height="326" alt="Screenshot 2026-11-30 at 3 37 08 PM" src="https://github.com/user-attachments/assets/1ddc1e04-00f7-40dd-97a6-6f2a51a9c23e" />

  -) Graph shows bytes of heap memory per stored order at the end of each run, for every data structure.
  -) Our structures cost no extra memory compared to the STL, so the speed differences come from the algorithms, not the memory. Aka our structure = same as STL, but still faster cause algorithm
  -) Roughly 85–90% of the heap memory comes from the order objects and the user history logs, which are the same across all four data structures, only indexing changes. 
    Aka, THEY ARE ALL COMPAREABLE - only thing thats changing is indexing
