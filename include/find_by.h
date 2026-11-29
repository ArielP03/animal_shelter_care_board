#ifndef FIND_BY_H
#define FIND_BY_H

#include <vector>

template <typename T, typename Predicate>
const T* findBy(const std::vector<T>& values, Predicate matches) {
    for (const T& value : values) {
        if (matches(value)) {
            return &value;
        }
    }
    return nullptr;
}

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
