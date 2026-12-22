#pragma once

#include <deque>
#include <mutex>
#include <optional>
#include <vector>
#include <utility>
#include <new>



// constexpr static size_t CACHE_LINE_SIZE = std::hardware_destructive_interference_size;
constexpr static size_t CACHE_LINE_SIZE = 128;

namespace myqueue {



template<typename T>
class Queue {
  public:
  virtual ~Queue() = default;
  virtual int publish(T&&) = 0;
  virtual std::optional<T> consume() = 0;
};


template<typename T>
class NaiveQueue : public Queue<T> {
  std::mutex m;
  std::deque<T> deq;

  public:
  NaiveQueue() = default;

  int publish(T&& item) override {
    std::lock_guard<std::mutex> lock(m);
    deq.push_back(std::move(item));
    return 0;
  }

  std::optional<T> consume() override {
    std::lock_guard<std::mutex> lock(m);
    if (deq.empty()) return std::nullopt;
    T item = std::move(deq.front());
    deq.pop_front();
    return item;
  }
};


template<typename T, size_t  N>
class SPSCQueue : public myqueue::Queue<T> {
  T arr[N];
  alignas(CACHE_LINE_SIZE) std::atomic<size_t> front_{0};
  alignas(CACHE_LINE_SIZE) std::atomic<size_t> back_{0};


  public:
  SPSCQueue() { }

  int publish(T&& item) override {
    size_t front = front_.load();    
    if (front - back_ >= N) {
      return -1;
    }

    arr[front%N] = std::forward<T>(item);
    front_.fetch_add(1);
    return 0;
  }

  std::optional<T> consume() override {
    size_t back= back_.load();    
    if (front_ == back) return std::nullopt;

    T item = std::move(arr[back%N]);
    back_.fetch_add(1); // can be cheaper
    return item;

  }
};



template<typename T, size_t  N>
class SPMCQueue : public myqueue::Queue<T> {
  std::pair<std::atomic<size_t>, T> arr[N];
  alignas(CACHE_LINE_SIZE) std::atomic<size_t> front_{0};
  alignas(CACHE_LINE_SIZE) std::atomic<size_t> back_{0};

  public:
  SPMCQueue() {
    for (size_t i = 0; i < N; ++i) {
      arr[i].first = i+1;
    }
  }

  int publish(T&& item) override {
    size_t front = front_.load();

    if (arr[front%N].first == front + 1) {
      arr[front%N].second = std::forward<T>(item);
      arr[front%N].first.store(front);
      front_.store(front + 1);
      return 0;
    } 

    return -1;
  }


  std::optional<T> consume() override { return try_consume(); }

  std::optional<T> try_consume() {
    size_t back = back_.load();

    if (back < front_ && back_.compare_exchange_strong(back, back+1)) {
      T tmp = std::move(arr[back%N].second);
      arr[back%N].first.store(back + N + 1);
      return tmp;
    }

    return std::nullopt;
  }
};



// template<typename T, size_t  N, size_t max_num_consumer = 16>
// class BroadcastQueue: public myqueue::Queue<T> {
//   std::pair<std::atomic<size_t>, T> arr[N];
//   alignas(CACHE_LINE_SIZE) std::atomic<size_t> front_{0};
//   alignas(CACHE_LINE_SIZE) std::atomic<size_t> consumers[16];
//
//   public:
//   BroadcastQueue() {
//     throw std::logic_error("not implemented");
//
//     for (size_t i = 0; i < N; ++i) {
//       arr[i].first = i+1;
//     }
//     for (int i = 0; i < max_num_consumer; ++i) {
//       consumers[i] = std::numeric_limits<size_t>::max();
//     }
//   }
//
//   // // возврошает первого потребитель
//   size_t get_consumer() {
//     for (int i =0; i < max_num_consumer; ++i) {
//       if (consumers[i] != std::numeric_limits<size_t>::max()) {
//         return consumers[i];
//       }
//     }
//   }
//
//   size_t add_consumer(size_t c) {
//     size_t pos = std::numeric_limits<size_t>::max();
//     for (int i =0; i < max_num_consumer; ++i) {
//       if (consumers[i] == std::numeric_limits<size_t>::max()) {
//         consumers[i] = get_consumer();
//         return i;
//       }
//     }
//
//   }
//   void remove_consumer(size_t c) { }
//
//   int publish(T&& item) override {
//     size_t front = front_.load();
//
//     if (arr[front%N].first == front + 1) {
//       arr[front%N].second = std::forward<T>(item);
//       arr[front%N].first.store(front);
//       front_.store(front + 1);
//       return 0;
//     } 
//
//     return -1;
//   }
//
//
//   // лучше не использовать 
//   std::optional<T> consume() override { return try_consume(0); }
//
//   std::optional<T> try_consume(size_t c) {
//   };
//
// };

}
