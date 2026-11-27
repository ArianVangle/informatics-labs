#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "../../../lab1/src/base/DynamicArray.hpp"
#include "../../../lab1/src/interfaces/IDictionary.hpp"
#include "../../../lab1/src/interfaces/IEnumerable.hpp"

inline size_t HashOf(const std::string& text) {
    uint64_t hash = 14695981039346656037ull;
    for (unsigned char c : text) {
        hash ^= c;
        hash *= 1099511628211ull;
    }
    return static_cast<size_t>(hash);
}

template <typename T>
size_t HashOf(const T& value) {
    return std::hash<T>()(value);
}

template <typename TKey, typename TValue>
struct HashNode {
    TKey key;
    TValue value;
    std::unique_ptr<HashNode> next;
};

template <typename TKey, typename TValue>
using Buckets = DynamicArray<std::unique_ptr<HashNode<TKey, TValue>>>;

template <typename TKey, typename TValue>
class HashEnumerator : public IEnumerator<TKey> {
public:
    explicit HashEnumerator(const Buckets<TKey, TValue>& buckets) : buckets_(buckets) {}

    bool MoveNext() override {
        if (current_ != nullptr) {
            current_ = current_->next.get();
        }
        while (current_ == nullptr && bucket_ < buckets_.GetLength()) {
            current_ = buckets_[bucket_].get();
            ++bucket_;
        }
        return current_ != nullptr;
    }

    const TKey& GetCurrent() const override {
        if (current_ == nullptr) {
            throw std::out_of_range("перечислитель не указывает на элемент");
        }
        return current_->key;
    }

    void Reset() override {
        bucket_ = 0;
        current_ = nullptr;
    }

private:
    const Buckets<TKey, TValue>& buckets_;
    size_t bucket_ = 0;
    const HashNode<TKey, TValue>* current_ = nullptr;
};

template <typename TKey, typename TValue>
class HashTable : public IDictionary<TKey, TValue>, public IEnumerable<TKey> {
    using Node = HashNode<TKey, TValue>;

public:
    explicit HashTable(size_t bucketCount = 8)
        : buckets_(MakeBuckets(bucketCount)), minBucketCount_(bucketCount) {}

    size_t GetCount() const override { return count_; }

    size_t GetBucketCount() const { return buckets_.GetLength(); }

    bool ContainsKey(const TKey& key) const override { return FindNode(key) != nullptr; }

    const TValue& Get(const TKey& key) const override {
        const Node* node = FindNode(key);
        if (node == nullptr) {
            throw std::out_of_range("ключа нет в словаре");
        }
        return node->value;
    }

    void Add(const TKey& key, const TValue& value) override {
        if (Node* node = FindNode(key)) {
            node->value = value;
            return;
        }
        if ((count_ + 1) * 4 > buckets_.GetLength() * 3) {
            Rehash(buckets_.GetLength() * 2);
        }
        std::unique_ptr<Node>& head = buckets_[IndexOf(key)];
        head = std::make_unique<Node>(Node{key, value, std::move(head)});
        ++count_;
    }

    void Remove(const TKey& key) override {
        std::unique_ptr<Node>* link = &buckets_[IndexOf(key)];
        while (*link != nullptr) {
            if ((*link)->key == key) {
                std::unique_ptr<Node> removed = std::move(*link);
                *link = std::move(removed->next);
                --count_;

                const size_t bucketCount = GetBucketCount();
                if (bucketCount > minBucketCount_ && count_ <= bucketCount / 4) {
                    Rehash(bucketCount / 2);
                }
                return;
            }
            link = &(*link)->next;
        }
        throw std::out_of_range("ключа нет в словаре");
    }

    std::unique_ptr<IEnumerator<TKey>> GetEnumerator() const override {
        return std::make_unique<HashEnumerator<TKey, TValue>>(buckets_);
    }

private:
    static Buckets<TKey, TValue> MakeBuckets(size_t count) {
        Buckets<TKey, TValue> buckets;
        for (size_t i = 0; i < count; ++i) {
            buckets.Append(nullptr);
        }
        return buckets;
    }

    size_t IndexOf(const TKey& key) const {
        return HashOf(key) % buckets_.GetLength();
    }

    Node* FindNode(const TKey& key) const {
        for (Node* node = buckets_[IndexOf(key)].get(); node != nullptr; node = node->next.get()) {
            if (node->key == key) {
                return node;
            }
        }
        return nullptr;
    }

    void Rehash(size_t bucketCount) {
        Buckets<TKey, TValue> newBuckets = MakeBuckets(bucketCount);
        Buckets<TKey, TValue> old = std::move(buckets_);
        buckets_ = std::move(newBuckets);

        for (size_t i = 0; i < old.GetLength(); ++i) {
            std::unique_ptr<Node> node = std::move(old[i]);
            while (node != nullptr) {
                std::unique_ptr<Node> rest = std::move(node->next);
                std::unique_ptr<Node>& head = buckets_[IndexOf(node->key)];
                node->next = std::move(head);
                head = std::move(node);
                node = std::move(rest);
            }
        }
    }

    Buckets<TKey, TValue> buckets_;
    size_t minBucketCount_;
    size_t count_ = 0;
};