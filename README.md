# RideHail System — Three Data Structure Implementations

A ride-hailing system for cabs and bikes, built three times using three different data structures: **Linked List**, **AVL Tree**, and **B-Tree**. The core logic is the same in all three — only the underlying storage changes.

---

## What the system does

- Add and remove drivers and passengers
- Book a ride (finds the nearest free driver within 5 km)
- Complete a ride and calculate fare
- View available drivers, booking history, and driver earnings
- Find the top earning driver and the most frequent driver–passenger pair
- Search passengers by ID range
- All data is saved to text files and reloaded on next run

---

## The three implementations

### 1. Linked List
The simplest version. Drivers, passengers, and bookings are each stored in a singly linked list. Easy to understand but every search walks the entire list — O(n).

### 2. AVL Tree
Each entity (driver, passenger, booking) lives in its own self-balancing binary search tree, sorted by ID. After every insert or delete the tree automatically rotates to stay balanced, keeping search at O(log n) always.

### 3. B-Tree (Order 5)
Each entity is stored in a B-tree where every node can hold up to 4 records and 5 children. The tree stays short and wide, which means fewer comparisons to find any record. This is the same idea databases use internally.

---

## Why three versions?

This project was made to compare how swapping the data structure affects performance while keeping the same application on top. The linked list is the baseline, the AVL tree improves lookup speed, and the B-tree shows how real-world databases think about storage.
