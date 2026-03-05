# Programming Guidelines

This project applies a mix of procedural, OOP, and functional programming design patterns. More specifically, the following rules are applied throughout the project:

## Number of Instances

* **Single Instance** - if only a single instance of a variable should reside within the program, then confide that variable into a single file and only expose certain functions, which should be accessible everywhere, to interact with that variable. See `instance.hpp/cpp` as an example

* **Multiple Instances** - If multiple instances can be created of a single variable then encapsulate it into a class, even if your app may only need to use one instance of the variable. A good example of this is the `Device` class; even though the app currently only supports a single device at a time, you should technically be able to expand this into supporting multiple different devices simultaneously.

## Variations in Instances

If your app requires multiple different instances of a certain class, where most of their logic is the same except a few key differences, then embed a function-as-a-parameter into one of the methods in that class and use that function to populate different variations. A good example of this can be found in the constructor of the `DescriptorSets` class and with the `graphicsDescriptorSets` and `computeDescriptorSets` variables in `application.cpp`. These variables are similar for the most part and their only main difference is in their creation when we have to update their descriptor sets.

## No Copying and Only Moving for Vulkan Variables

Initializing certain vulkan variables may take quite a long time and a large amount of resources, so when we you encapsulate a vulkan pointer variable into a class you cannot simply create a deep-copy of it inside of a copy constructor. So, if you need to reassign a variable that is an instance of this class, what you need to do is make that variable a `unique_ptr` and have it reference a different memory location of the new class instance. A good example of this can be seen in the `swapChain` variable in `application.cpp`; the variable is reassigned inside another function, so instead of having to create a copy constructor or overload the assignment operator, you can simply update `swapChain` to reference a new memory location. `unique_ptr`s are ideal for this case, and not something like `shared_ptr`s, because they only invoke the move-operator and only one variable can reference a memory location at a time. See [the `unique_ptr` docs](https://en.cppreference.com/w/cpp/memory/unique_ptr) and [the `shared_ptr` docs](https://en.cppreference.com/w/cpp/memory/shared_ptr)

## Keep Vulkan Variables Alive

Many of the vulkan variables are embedded within classes. We must keep their memory alive within the program, and since instances are frequently being deallocated from the compiler, we must either:

1. decalre the variable as `static`
2. overload the [move assignment operator](https://www.geeksforgeeks.org/move-assignment-operator-in-cpp-11/)
3. declare the instance as a `unique_ptr` to the class (__recommended__)
