#pragma once
#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>

using namespace std;

template <typename T>
class BlockingQueue {
public:
    explicit BlockingQueue(size_t maxSize = 0) : maxSize_(maxSize) {}

    void push(T item) {
        unique_lock<mutex> lock(mtx_);
        if (maxSize_ > 0) {
            notFull_.wait(lock, [&] { return queue_.size() < maxSize_ || closed_; });
        }
        if (closed_) return;
        queue_.push(move(item));
        notEmpty_.notify_one();
    }

    optional<T> pop() {
        unique_lock<mutex> lock(mtx_);
        notEmpty_.wait(lock, [&] { return !queue_.empty() || closed_; });
        if (queue_.empty()) return nullopt;
        T item = move(queue_.front());
        queue_.pop();
        notFull_.notify_one();
        return item;
    }

    void close() {
        {
            lock_guard<mutex> lock(mtx_);
            closed_ = true;
        }
        notEmpty_.notify_all();
        notFull_.notify_all();
    }

    bool isClosed() const {
        lock_guard<mutex> lock(mtx_);
        return closed_;
    }

private:
    queue<T> queue_;
    mutable mutex mtx_;
    condition_variable notEmpty_;
    condition_variable notFull_;
    size_t maxSize_;
    bool closed_ = false;
};