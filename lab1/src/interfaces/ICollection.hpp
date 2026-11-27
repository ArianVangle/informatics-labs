#pragma once

#include <cstddef>

template <typename T>
class ICollection {
public:
    virtual ~ICollection() = default;
    virtual size_t GetCount() const = 0;
    virtual bool Contains(const T& value) const = 0;
    virtual const T& Get(size_t index) const = 0;
};
