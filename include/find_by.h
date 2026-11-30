// Prevents multiple inclusion of this header file
#ifndef FIND_BY_H
#define FIND_BY_H

#include <vector>

// Template - works with different object types and matching rules - 
// this version searches a read-only list
template <typename T, typename Predicate>
const T* findBy(const std::vector<T>& values, Predicate matches) {
    for (const T& value : values) {
        if (matches(value)) {
            return &value;
        }
    }
	// No match was found, so returns a null pointer
    return nullptr;
}

// Overload - searches a list whose objects can be changed
template <typename T, typename Predicate>
T* findBy(std::vector<T>& values, Predicate matches) {
    for (T& value : values) {
        if (matches(value)) {
            return &value;
        }
    }
    return nullptr;
}

#endif
