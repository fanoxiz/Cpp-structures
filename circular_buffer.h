#pragma once
#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <type_traits>

#define ONLY_DYNAMIC  template <typename U = void, std::enable_if_t<is_dynamic, U>* = nullptr>
#define ONLY_STATIC   template <typename U = void, std::enable_if_t< is_static, U>* = nullptr>

constexpr size_t DYNAMIC_CAPACITY = std::numeric_limits<std::size_t>::max();

template <bool IsDynamic> struct iterator_capacity;
template <> struct iterator_capacity<true>  {
  size_t iter_cap_;
  iterator_capacity(size_t iter_cap = 0) noexcept : iter_cap_(iter_cap) {}
};
template <> struct iterator_capacity<false> {};

template <typename T, size_t Capacity = DYNAMIC_CAPACITY>
class CircularBuffer {
private:

  static constexpr bool is_dynamic = (Capacity == DYNAMIC_CAPACITY);
  static constexpr bool is_static = !is_dynamic;

  struct StaticStorage {
    alignas(alignof(T)) std::array<std::byte, Capacity * sizeof(T)> storage;
  };

  std::conditional_t<is_static,
                     StaticStorage,
                     T*> container;
  size_t sz_ = 0;
  size_t head_ = 0;
  size_t tail_ = 0;
  std::conditional_t<is_dynamic, size_t, std::false_type> cap_;

  T *data() {
    if constexpr (is_dynamic) {
      return container;
    } else {
      return reinterpret_cast<T*>(container.storage.data());
    }
  }

  const T *data() const {
    if constexpr (is_dynamic) {
      return container;
    } else {
      return reinterpret_cast<const T*>(container.storage.data());
    }
  }

  size_t AbsIndex(size_t index) const { return (head_ + index) % capacity(); }

  size_t Next(size_t index) const { return (index + 1ULL) % capacity(); }

  size_t Prev(size_t index) const {
    return (index + capacity() - 1ULL) % capacity();
  }

public:

  ONLY_DYNAMIC explicit CircularBuffer(size_t capacity) {
    container = reinterpret_cast<T *>(new std::byte[capacity * sizeof(T)]);
    cap_ = capacity;
  }

  ONLY_STATIC explicit CircularBuffer() noexcept {}

  ONLY_STATIC explicit CircularBuffer(size_t capacity) {
    if (capacity != Capacity) {
      throw std::invalid_argument("Capacity does not match");
    }
  }

  CircularBuffer(const CircularBuffer& other) {
    if constexpr (is_dynamic) {
      container = reinterpret_cast<T *>(new std::byte[other.capacity() * sizeof(T)]);
      cap_ = other.capacity();
    }
    size_t constructed = 0;
    try {
      for (size_t i = 0; i < other.sz_; ++i) {
        new (data() + i) T(other[i]);
        ++constructed;
      }
      sz_ = other.sz_;
      head_ = 0;
      tail_ = (sz_ == capacity() ? 0 : sz_);
    } catch (...) {
      for (size_t i = 0; i < constructed; ++i) {
        (data() + i)->~T();
      }
      if constexpr (is_dynamic) {
        delete[] reinterpret_cast<std::byte *>(container);
      }
      throw;
    }
  }

  CircularBuffer& operator=(const CircularBuffer& other) {
    if (this != &other) {
      if constexpr (is_dynamic) {
        CircularBuffer temp(other);
        swap(temp);
      }
      else {
        size_t i = 0;
        for (; i < std::min(sz_, other.sz_); ++i) {
          (*this)[i] = other[i];
        }
        if (sz_ > other.sz_) {
          for (; i < std::max(sz_, other.sz_); ++i) {
            tail_ = Prev(tail_);
            (data() + tail_)->~T();
          }
        }
        else {
          for (; i < std::max(sz_, other.sz_); ++i) {
            new (data() + tail_) T(other[i]);
            tail_ = Next(tail_);
          }
        }
        sz_ = other.sz_;
      }
    }
    return *this;
  }

  ~CircularBuffer() {
    for (size_t i = 0; i < sz_; ++i) {
      (data()[AbsIndex(i)]).~T();
    }
    if constexpr (is_dynamic) {
      delete[] reinterpret_cast<std::byte*>(container);
    }
  }

  template <bool IsConst>
  class common_iterator : public iterator_capacity<is_dynamic> {
    friend CircularBuffer;

  public:
    using iterator_category     = std::random_access_iterator_tag;
    using value_type            = T;
    using pointer               = std::conditional_t<IsConst, const T, T>*;
    using reference             = std::conditional_t<IsConst, const T, T>&;
    using difference_type       = std::ptrdiff_t;

  private:
    pointer ptr_;
    size_t head_index_;
    size_t rel_idx_;

  public:
    ONLY_DYNAMIC common_iterator(pointer ptr, size_t head_index,
                                 size_t relative_index,
                                 size_t iter_cap) noexcept :
      iterator_capacity<true>(iter_cap)
    {
      ptr_ = ptr;
      head_index_ = head_index;
      rel_idx_ = relative_index;
    }

    ONLY_STATIC common_iterator(pointer ptr, size_t head_index,
                                size_t relative_index) noexcept :
      ptr_(ptr), head_index_(head_index), rel_idx_(relative_index)
    {}

    template <bool OtherIsConst, typename = std::enable_if_t<!OtherIsConst && IsConst>>
    common_iterator(const common_iterator<OtherIsConst> &other) noexcept :
      ptr_(other.ptr_), head_index_(other.head_index_), rel_idx_(other.rel_idx_)
    {
      if constexpr (is_dynamic) {
        this->iter_cap_ = other.iter_cap_;
      }
    }

    reference operator*() const noexcept {
      size_t cap;
      if constexpr (is_dynamic) {
        cap = this->iter_cap_;
      } else {
        cap = Capacity;
      }
      return ptr_[(head_index_ + rel_idx_) % cap];
    }

    pointer operator->() const noexcept {
      size_t cap;
      if constexpr (is_dynamic) {
        cap = this->iter_cap_;
      } else {
        cap = Capacity;
      }
      return &ptr_[(head_index_ + rel_idx_) % cap];
    }

    common_iterator& operator++() noexcept {
      ++rel_idx_;
      return *this;
    }

    common_iterator operator++(int) noexcept {
      common_iterator temp(*this);
      ++(*this);
      return temp;
    }

    common_iterator& operator--() noexcept {
      --rel_idx_;
      return *this;
    }

    common_iterator operator--(int) noexcept {
      common_iterator temp(*this);
      --(*this);
      return temp;
    }

    common_iterator& operator+=(difference_type n) noexcept {
      rel_idx_ += n;
      return *this;
    }

    common_iterator& operator-=(difference_type n) noexcept {
      rel_idx_ -= n;
      return *this;
    }

    common_iterator operator+(difference_type n) const noexcept {
      common_iterator temp(*this);
      temp += n;
      return temp;
    }

    common_iterator operator-(difference_type n) const noexcept {
      common_iterator temp(*this);
      temp -= n;
      return temp;
    }

    difference_type operator-(const common_iterator& other) const noexcept {
      return static_cast<difference_type>(rel_idx_) -
             static_cast<difference_type>(other.rel_idx_);
    }

    bool operator==(const common_iterator& other) const noexcept {
      return rel_idx_ == other.rel_idx_;
    }

    bool operator!=(const common_iterator& other) const noexcept {
      return !(*this == other);
    }

    bool operator<(const common_iterator& other) const noexcept {
      return rel_idx_ < other.rel_idx_;
    }

    bool operator>(const common_iterator& other) const noexcept {
      return rel_idx_ > other.rel_idx_;
    }

    bool operator<=(const common_iterator& other) const noexcept {
      return !(*this > other);
    }

    bool operator>=(const common_iterator& other) const noexcept {
      return !(*this < other);
    }
  };

  using iterator                  = common_iterator<false>;
  using const_iterator            = common_iterator<true>;
  using reverse_iterator          = std::reverse_iterator<iterator>;
  using const_reverse_iterator    = std::reverse_iterator<const_iterator>;

  iterator begin() noexcept {
    if constexpr (is_dynamic) {
      return iterator(data(), head_, 0, capacity());
    } else {
      return iterator(data(), head_, 0);
    }
  }

  iterator end() noexcept {
    if constexpr (is_dynamic) {
      return iterator(data(), head_, size(), capacity());
    } else {
      return iterator(data(), head_, size());
    }
  }

  const_iterator begin() const noexcept {
    if constexpr (is_dynamic) {
      return const_iterator(data(), head_, 0, capacity());
    } else {
      return const_iterator(data(), head_, 0);
    }
  }

  const_iterator end() const noexcept {
    if constexpr (is_dynamic) {
      return const_iterator(data(), head_, size(), capacity());
    } else {
      return const_iterator(data(), head_, size());
    }
  }

  const_iterator cbegin() const noexcept { return begin(); }

  const_iterator cend() const noexcept { return end(); }

  reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }

  reverse_iterator rend() noexcept { return reverse_iterator(begin()); }

  const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator(end());
  }

  const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator(begin());
  }

  const_reverse_iterator crbegin() const noexcept { return rbegin(); }

  const_reverse_iterator crend() const noexcept { return rend(); }

  template <bool IsConst>
  friend common_iterator<IsConst> operator+(long long n, common_iterator<IsConst> it) {
    return it += n;
  }

  void push_back(const T& el) {
    T temp(el);
    if (full()) {
      (data() + head_)->~T();
      head_ = Next(head_);
    } else {
      ++sz_;
    }
    new (data() + tail_) T(std::move(temp));
    tail_ = Next(tail_);
  }

  void push_front(const T& el) {
    T temp(el);
    if (full()) {
      tail_ = Prev(tail_);
      (data() + tail_)->~T();
    } else {
      ++sz_;
    }
    head_ = Prev(head_);
    new (data() + head_) T(temp);
  }

  void pop_back() noexcept {
    tail_ = Prev(tail_);
    (data() + tail_)->~T();
    --sz_;
  }

  void pop_front() noexcept {
    (data() + head_)->~T();
    head_ = Next(head_);
    --sz_;
  }

  void insert(iterator pos, const T& value) {
    size_t pos_index = pos - begin();
    if (full() && pos_index == 0) {
      return;
    }
    CircularBuffer new_buf(capacity());
    int skip_cnt = (full() ? 1 : 0);
    size_t original_size = sz_;
    for (size_t i = 0; i < pos_index - skip_cnt; ++i) {
      new_buf.push_back((*this)[i + skip_cnt]);
    }
    new_buf.push_back(value);
    for (size_t i = pos_index - skip_cnt; i < original_size - skip_cnt; ++i) {
      new_buf.push_back((*this)[i + skip_cnt]);
    }
    swap(new_buf);
  }

  void erase(iterator pos) {
    for (size_t i = pos - begin(); i < sz_ - 1; ++i) {
      (*this)[i] = std::move((*this)[i + 1]);
    }
    (data() + AbsIndex(sz_ - 1))->~T();
    tail_ = (--sz_ > 0 ? Prev(tail_) : 0);
  }

  void swap(CircularBuffer& other) {
    if constexpr (is_dynamic) {
      std::swap(cap_, other.cap_);
    }
    std::swap(container, other.container);
    std::swap(sz_, other.sz_);
    std::swap(head_, other.head_);
    std::swap(tail_, other.tail_);
  }

  size_t size() const noexcept { return sz_; }

  size_t capacity() const noexcept {
    if constexpr (is_static) {
      return Capacity;
    } else {
      return cap_;
    }
  }

  bool empty() const noexcept { return sz_ == 0ULL; }

  bool full() const noexcept { return sz_ == capacity(); }

  T& operator[](size_t index) { return *(data() + AbsIndex(index)); }

  const T& operator[](size_t index) const {
    return *(data() + AbsIndex(index));
  }

  T& at(size_t index) {
    if (index >= sz_) {
      throw std::out_of_range("index out of range");
    }
    return (*this)[index];
  }

  const T& at(size_t index) const {
    if (index >= sz_) {
      throw std::out_of_range("index out of range");
    }
    return (*this)[index];
  }

};
