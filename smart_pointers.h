#pragma once
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <typename T>
class EnableSharedFromThis;

struct BaseControlBlock {
  size_t shared_count_ = 0ULL;
  size_t weak_count_ = 0ULL;

  virtual void destroy_object() = 0;
  virtual void destroy_self() = 0;
  virtual ~BaseControlBlock() = default;

  void increment_shared() noexcept {
    ++shared_count_;
  }
  
  void increment_weak() noexcept {
    ++weak_count_;
  }
  
  bool decrement_shared() noexcept {
    if (--shared_count_ == 0) {
      destroy_object();
      decrement_weak();
      return true;
    }
    return false;
  }
  
  bool decrement_weak() noexcept {
    if (--weak_count_ == 0) {
      destroy_self();
      return true;
    }
    return false;
  }
  
  size_t get_shared_count() const noexcept {
    return shared_count_;
  }
};

template <typename T>
struct DefaultDeleter {
  void operator()(T* p) const {
    delete p;
  }
};

template <typename Y, typename Deleter, typename Alloc>
struct ControlBlock : BaseControlBlock {
  using CBAlloc = typename std::allocator_traits<Alloc>::template rebind_alloc<ControlBlock>;
  using CBAllocTraits = std::allocator_traits<CBAlloc>;

  Y* ptr_to_delete_;
  Deleter deleter_;
  Alloc alloc_;

  ControlBlock(Y* p, Deleter d, const Alloc& a) :
    ptr_to_delete_(p),
    deleter_(std::move(d)),
    alloc_(a)
  {}

  void destroy_object() override {
    if (ptr_to_delete_ != nullptr) {
      deleter_(ptr_to_delete_);
      ptr_to_delete_ = nullptr;
    }
  }

  void destroy_self() override {
    CBAlloc alloc(alloc_);
    this->~ControlBlock();
    CBAllocTraits::deallocate(alloc, this, 1);
  }
};

template <typename T, typename Alloc>
struct ControlBlockMakeShared : BaseControlBlock {
  using CBAlloc = typename std::allocator_traits<Alloc>::template rebind_alloc<ControlBlockMakeShared>;
  using CBAllocTraits = std::allocator_traits<CBAlloc>;

  Alloc alloc_;
  alignas(T) std::byte storage_[sizeof(T)];

  template <typename... Args>
  ControlBlockMakeShared(const Alloc& a, Args&&... args) : alloc_(a) {
    std::allocator_traits<Alloc>::construct(alloc_, get_object_ptr(), std::forward<Args>(args)...);
  }

  T* get_object_ptr() noexcept {
    return reinterpret_cast<T*>(storage_);
  }

  void destroy_object() override {
    std::allocator_traits<Alloc>::destroy(alloc_, get_object_ptr());
  }

  void destroy_self() override {
    CBAlloc alloc(alloc_);
    this->~ControlBlockMakeShared();
    CBAllocTraits::deallocate(alloc, this, 1);
  }
};

template <typename First, typename Second>
using must_convert = std::enable_if_t<std::is_convertible_v<First*, Second*>>;

template <typename T>
class SharedPtr {

  template <typename U> friend class SharedPtr;
  template <typename U> friend class WeakPtr;
  template <typename T_, typename Alloc, typename... Args>
  friend SharedPtr<T_> CreateShared(const Alloc& a, Args&&... args);

private:

  T* ptr_ = nullptr;
  BaseControlBlock* cb_ = nullptr;

  template <typename Alloc>
  SharedPtr(ControlBlockMakeShared<T, Alloc>* cbms) noexcept :
    ptr_(cbms != nullptr ? cbms->get_object_ptr() : nullptr),
    cb_(cbms)
  {}

  SharedPtr(T* p, BaseControlBlock* bcb) noexcept : ptr_(p), cb_(bcb) {}

  void add_ref() noexcept {
    if (cb_ != nullptr) {
      cb_->increment_shared();
    }
  }

  void release() noexcept {
    if (cb_ != nullptr) {
      cb_->decrement_shared();
    }
    ptr_ = nullptr;
    cb_ = nullptr;
  }

  template <typename Y, typename Deleter, typename Alloc>
  void createControlBlock(Y* p, Deleter d, const Alloc& a) {
    using CB = ControlBlock<Y, Deleter, Alloc>;
    using CBAllocTraits = typename CB::CBAllocTraits;

    typename CB::CBAlloc cb_alloc(a);
    CB* new_cb = CBAllocTraits::allocate(cb_alloc, 1);
    try {
      ::new (static_cast<void*>(new_cb)) CB(p, std::move(d), a);
      cb_ = new_cb;
      cb_->shared_count_ = 1;
      cb_->weak_count_ = 1;
      SharedPtr<T>::init_enable_shared_from_this(p, cb_);
    } catch (...) {
      CBAllocTraits::deallocate(cb_alloc, new_cb, 1);
      cb_ = nullptr;
      throw;
    }
  }

  template <typename Y_ptr_type, typename P = std::remove_pointer_t<Y_ptr_type>>
  static void init_enable_shared_from_this(Y_ptr_type obj_ptr, BaseControlBlock* cb) {
    if (obj_ptr == nullptr || cb == nullptr) {
      return;
    }

    using T_esft = std::remove_cv_t<P>;

    if constexpr (std::is_base_of_v<EnableSharedFromThis<T_esft>, P>) {
      auto esft_base_ptr = const_cast<EnableSharedFromThis<T_esft>*>(static_cast<const EnableSharedFromThis<T_esft>*>(obj_ptr));
      esft_base_ptr->weak_this_.ptr_ = const_cast<T_esft*>(static_cast<const T_esft*>(obj_ptr));
      esft_base_ptr->weak_this_.cb_ = cb;
      esft_base_ptr->weak_this_.add_ref();
    }
  }

public:
  SharedPtr() noexcept = default;

  template <typename Y, typename = must_convert<Y, T>>
  explicit SharedPtr(Y* p) : ptr_(p) {
    if (p == nullptr) {
      return;
    }
    try {
      createControlBlock(p, DefaultDeleter<Y>(), std::allocator<char>());
    } catch (...) {
      ptr_ = nullptr;
      throw;
    }
  }

  template <typename Y, typename Deleter, typename = must_convert<Y, T>>
  SharedPtr(Y* p, Deleter d) : ptr_(p) {
    if (p == nullptr) {
      return;
    }
    try {
      using Alloc = std::allocator<char>;
      createControlBlock(p, std::move(d), Alloc());
    } catch (...) {
      ptr_ = nullptr;
      throw;
    }
  }

  template <typename Y, typename Deleter, typename Alloc, typename = must_convert<Y, T>>
  SharedPtr(Y* p, Deleter d, const Alloc& a) : ptr_(p) {
    if (p == nullptr) {
      return;
    }
    try {
      createControlBlock(p, std::move(d), a);
    } catch (...) {
      ptr_ = nullptr;
      throw;
    }
  }

  SharedPtr(const SharedPtr& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
    add_ref();
  }

  SharedPtr(SharedPtr&& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
    other.ptr_ = nullptr;
    other.cb_ = nullptr;
  }

  template <typename U>
  SharedPtr(const SharedPtr<U>& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
    add_ref();
  }

  template <typename U>
  SharedPtr(SharedPtr<U>&& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
    other.ptr_ = nullptr;
    other.cb_ = nullptr;
  }

  SharedPtr& operator=(SharedPtr other) noexcept {
    other.swap(*this);
    return *this;
  }

  ~SharedPtr() { release(); }

  void reset() noexcept {
    SharedPtr().swap(*this);
  }

  template <typename Y>
  void reset(Y* p) {
    SharedPtr(p).swap(*this);
  }

  void swap(SharedPtr& other) noexcept {
    std::swap(ptr_, other.ptr_);
    std::swap(cb_, other.cb_);
  }

  T* get() const noexcept {
    return ptr_;
  }

  T& operator*() const noexcept {
    return *ptr_;
  }

  T* operator->() const noexcept {
    return ptr_;
  }

  size_t use_count() const noexcept {
    return cb_ != nullptr ? cb_->get_shared_count() : 0;
  }
  
  explicit operator bool() const noexcept {
    return ptr_ != nullptr;
  }
};

template <typename T>
class WeakPtr {
  template <typename U> friend class SharedPtr;
  template <typename U> friend class WeakPtr;

private:
  T* ptr_ = nullptr;
  BaseControlBlock* cb_ = nullptr;

  void add_ref() noexcept {
    if (cb_ != nullptr) {
      cb_->increment_weak();
    }
  }

  void release() noexcept {
    if (cb_ != nullptr) {
      cb_->decrement_weak();
    }
    ptr_ = nullptr;
    cb_ = nullptr;
  }

public:
  WeakPtr() noexcept = default;

  template <typename U, typename = must_convert<U, T>>
  WeakPtr(const SharedPtr<U>& shared) noexcept : ptr_(shared.ptr_), cb_(shared.cb_) {
    add_ref();
  }

  WeakPtr(const WeakPtr& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
    add_ref();
  }

  WeakPtr(WeakPtr&& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
    other.ptr_ = nullptr;
    other.cb_ = nullptr;
  }

  template <typename U>
  WeakPtr(const WeakPtr<U>& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
    add_ref();
  }

  template <typename U>
  WeakPtr(WeakPtr<U>&& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
    other.ptr_ = nullptr;
    other.cb_ = nullptr;
  }

  ~WeakPtr() { release(); }

  WeakPtr& operator=(WeakPtr other) noexcept {
    other.swap(*this);
    return *this;
  }

  template <typename U>
  WeakPtr& operator=(const SharedPtr<U>& shared) noexcept {
    WeakPtr temp(shared);
    temp.swap(*this);
    return *this;
  }

  void swap(WeakPtr& other) noexcept {
    std::swap(ptr_, other.ptr_);
    std::swap(cb_, other.cb_);
  }

  void reset() noexcept { release(); }

  size_t use_count() const noexcept {
    return cb_ != nullptr ? cb_->get_shared_count() : 0;
  }
  
  bool expired() const noexcept {
    return cb_ == nullptr || cb_->get_shared_count() == 0;
  }

  SharedPtr<T> lock() const noexcept {
    if (cb_ != nullptr && cb_->get_shared_count() > 0) {
      cb_->increment_shared();
      return SharedPtr<T>(ptr_, cb_);
    } else {
      return SharedPtr<T>();
    }
  }
};

template <typename T_obj, typename Alloc, typename... Args>
SharedPtr<T_obj> CreateShared(const Alloc& a, Args&&... args) {
  using CB = ControlBlockMakeShared<T_obj, Alloc>;
  using CBAllocTraits = typename CB::CBAllocTraits;

  typename CB::CBAlloc cballoc(a);
  CB* cb = CBAllocTraits::allocate(cballoc, 1);
  T_obj* obj_ptr = nullptr;
  try {
    ::new (static_cast<void*>(cb)) CB(a, std::forward<Args>(args)...);
    cb->shared_count_ = 1;
    cb->weak_count_ = 1;

    obj_ptr = cb->get_object_ptr();
    SharedPtr<T_obj>::init_enable_shared_from_this(obj_ptr, cb);
    return SharedPtr<T_obj>(cb);

  } catch (...) {
    CBAllocTraits::deallocate(cballoc, cb, 1);
    throw;
  }
}

template <typename T, typename... Args>
SharedPtr<T> makeShared(Args&&... args) {
  using Alloc = std::allocator<T>;
  return CreateShared<T, Alloc>(Alloc(), std::forward<Args>(args)...);
}

template <typename T, typename Alloc, typename... Args>
SharedPtr<T> allocateShared(const Alloc& a, Args&&... args) {
  return CreateShared<T, Alloc>(a, std::forward<Args>(args)...);
}

template <typename T>
class EnableSharedFromThis {
  template <typename U> friend class SharedPtr;

protected:
  EnableSharedFromThis() noexcept = default;
  EnableSharedFromThis(const EnableSharedFromThis&) noexcept = default;
  EnableSharedFromThis& operator=(const EnableSharedFromThis&) noexcept = default;
  ~EnableSharedFromThis() = default;

public:
  SharedPtr<T> shared_from_this() {
    SharedPtr<T> sp = weak_this_.lock();
    if (!sp) {
      throw std::bad_weak_ptr();
    }
    return sp;
  }

  SharedPtr<const T> shared_from_this() const {
    SharedPtr<const T> sp = weak_this_.lock();
    if (!sp) {
      throw std::bad_weak_ptr();
    }
    return sp;
  }

private:
  WeakPtr<T> weak_this_;
};
