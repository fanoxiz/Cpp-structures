#pragma once
#include <iterator>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template <typename T, typename Alloc = std::allocator<T>>
class List {
private:

  template <typename, typename, typename, typename, typename>
  friend class UnorderedMap;

  struct ListBaseNode {
    ListBaseNode* prev = nullptr;
    ListBaseNode* next = nullptr;
  };

  struct ListNode : public ListBaseNode {
    T value;
    template <typename... Args>
    ListNode(Args&&... args) : value(std::forward<Args>(args)...) {}
  };
  
  ListBaseNode* start_;
  ListBaseNode* end_;
  size_t sz_;

  using AllocTraits         = std::allocator_traits<Alloc>;
  using AllocNode           = typename AllocTraits::template rebind_alloc<ListNode>;
  using AllocNodeTraits     = std::allocator_traits<AllocNode>;
  using AllocBaseNode       = typename AllocTraits::template rebind_alloc<ListBaseNode>;
  using AllocBaseNodeTraits = std::allocator_traits<AllocBaseNode>;

  using AllocPair = typename AllocTraits::template
  rebind_alloc<decltype(static_cast<ListNode*>(start_->next)->value.key_value)>;
  using AllocPairTraits = std::allocator_traits<AllocPair>;

  [[no_unique_address]] Alloc alloc_;
  [[no_unique_address]] AllocNode alloc_node_;
  [[no_unique_address]] AllocBaseNode alloc_base_node_;

  void DefaultInit() {
    start_ = AllocBaseNodeTraits::allocate(alloc_base_node_, 1);
    end_ = AllocBaseNodeTraits::allocate(alloc_base_node_, 1);
    AllocBaseNodeTraits::construct(alloc_base_node_, start_);
    AllocBaseNodeTraits::construct(alloc_base_node_, end_);
    start_->next = end_;
    end_->prev = start_;
    sz_ = 0ULL;
  }
  
  void DestroyNode(ListNode* node) {
    AllocPair alloc_pair(alloc_);
    AllocPairTraits::destroy(alloc_pair, &node->value.key_value);
    AllocNodeTraits::deallocate(alloc_node_, node, 1);
  }

  template <bool IsConst>
  class common_iterator {
  private:

    friend class List;
    template <typename, typename, typename, typename, typename>
    friend class UnorderedMap;

    ListBaseNode* node_ = nullptr;

  public:

    using iterator_category = std::bidirectional_iterator_tag;
    using value_type        = T;
    using pointer           = std::conditional_t<IsConst, const T, T>*;
    using reference         = std::conditional_t<IsConst, const T, T>&;
    using difference_type   = std::ptrdiff_t;

    common_iterator(ListBaseNode* node = nullptr) : node_(node) {}

    template <bool OtherIsConst, typename = std::enable_if_t<!OtherIsConst && IsConst>>
    common_iterator(const common_iterator<OtherIsConst>& other) noexcept :
      node_(other.node_)
    {}

    reference operator* ()  const noexcept {
      return static_cast<ListNode*>(node_)->value;
    }
    
    pointer   operator->()  const noexcept {
      return &(operator*());
    }
    
    common_iterator& operator++()     noexcept {
      node_ = node_->next;
      return *this;
    }
    
    common_iterator  operator++(int)  noexcept {
      common_iterator temp(*this);
      node_ = node_->next;
      return temp;
    }

    common_iterator& operator--()     noexcept {
      node_ = node_->prev;
      return *this;
    }

    common_iterator  operator--(int)  noexcept {
      common_iterator temp(*this);
      node_ = node_->prev;
      return temp;
    }

    template<bool OtherIsConst>
    bool operator==(const common_iterator<OtherIsConst>& other) const noexcept {
      return node_ == other.node_;
    }
    
    template<bool OtherIsConst>
    bool operator!=(const common_iterator<OtherIsConst>& other) const noexcept {
      return node_ != other.node_;
    }

  };

  using iterator =        common_iterator<false>;
  using const_iterator =  common_iterator<true>;

  iterator begin()              noexcept { return iterator(start_->next); }
  iterator end()                noexcept { return iterator(end_); }
  const_iterator begin()  const noexcept { return const_iterator(start_->next); }
  const_iterator end()    const noexcept { return const_iterator(end_); }
  const_iterator cbegin() const noexcept { return begin(); }
  const_iterator cend()   const noexcept { return end(); }

  List() :
    alloc_(),
    alloc_node_(alloc_),
    alloc_base_node_(alloc_)
  {
    DefaultInit();
  }

  List(const List& other) :
    alloc_(AllocTraits::select_on_container_copy_construction(other.alloc_)),
    alloc_node_(alloc_),
    alloc_base_node_(alloc_)
  {
    DefaultInit();
    for (auto it = other.cbegin(); it != other.cend(); ++it) {
      ListNode* new_node = AllocNodeTraits::allocate(alloc_node_, 1);
      try {
        AllocNodeTraits::construct(alloc_node_, new_node, *it);
      } catch (...) {
        AllocNodeTraits::deallocate(alloc_node_, new_node, 1);
        throw;
      }
      new_node->prev = end_->prev;
      new_node->next = end_;
      end_->prev->next = new_node;
      end_->prev = new_node;
      ++sz_;
    }
  }
  
  List& operator=(const List& other) {
    if (this != &other) {
      using Propagate = typename AllocTraits::propagate_on_container_copy_assignment;
      if constexpr (Propagate::value) {
        alloc_ = other.alloc_;
        alloc_node_ = other.alloc_node_;
        alloc_base_node_ = other.alloc_base_node_;
      }
      List temp(other);
      swap(temp);
    }
    return *this;
  }

  List(List&& other) noexcept :
    start_(std::exchange(other.start_, nullptr)),
    end_(std::exchange(other.end_, nullptr)),
    sz_(std::exchange(other.sz_, 0ULL)),
    alloc_(std::move(other.alloc_)),
    alloc_node_(std::move(other.alloc_node_)),
    alloc_base_node_(std::move(other.alloc_base_node_))
  {
    if (other.start_ == nullptr || other.end_ == nullptr) {
      other.DefaultInit();
    }
  }
  
  List& operator=(List&& other) noexcept {
    if (this != &other) {
      clear();
      if (start_ != nullptr) {
        AllocBaseNodeTraits::destroy(alloc_base_node_, start_);
        AllocBaseNodeTraits::deallocate(alloc_base_node_, start_, 1);
      }
      if (end_ != nullptr) {
        AllocBaseNodeTraits::destroy(alloc_base_node_, end_);
        AllocBaseNodeTraits::deallocate(alloc_base_node_, end_, 1);
      }
      using POCMA = typename AllocTraits::propagate_on_container_move_assignment;
      if constexpr (POCMA::value) {
        alloc_ = std::move(other.alloc_);
        alloc_node_ = std::move(other.alloc_node_);
        alloc_base_node_ = std::move(other.alloc_base_node_);
      }
      start_ = std::exchange(other.start_, nullptr);
      end_ = std::exchange(other.end_, nullptr);
      sz_ = std::exchange(other.sz_, 0ULL);
      if (start_ == nullptr) {
        DefaultInit();
      } else {
        other.DefaultInit();
      }
    }
    return *this;
  }

  void swap(List& other) {
    using POCCA = typename AllocTraits::propagate_on_container_swap;
    if constexpr (POCCA::value) {
      std::swap(alloc_, other.alloc_);
      std::swap(alloc_node_, other.alloc_node_);
      std::swap(alloc_base_node_, other.alloc_base_node_);
    }
    std::swap(start_, other.start_);
    std::swap(end_, other.end_);
    std::swap(sz_, other.sz_);
  }
  
  ~List() {
    if (sz_ != 0ULL) {
      AllocPair alloc_pair(alloc_);
      ListBaseNode* cur_basenode = start_->next;
      while (cur_basenode != end_) {
        ListNode* cur_node = static_cast<ListNode*>(cur_basenode);
        cur_basenode = cur_basenode->next;
        DestroyNode(cur_node);
      }
    }
    AllocBaseNodeTraits::destroy(alloc_base_node_, start_);
    AllocBaseNodeTraits::deallocate(alloc_base_node_, start_, 1);
    AllocBaseNodeTraits::destroy(alloc_base_node_, end_);
    AllocBaseNodeTraits::deallocate(alloc_base_node_, end_, 1);
  }

  void clear() noexcept {
    AllocPair alloc_pair(alloc_);
    ListBaseNode* cur_basenode = start_->next;
    while (cur_basenode != end_) {
      ListNode* cur_node = static_cast<ListNode*>(cur_basenode);
      cur_basenode = cur_basenode->next;
      DestroyNode(cur_node);
    }
    start_->next = end_;
    end_->prev = start_;
    sz_ = 0ULL;
  }

  size_t size() const noexcept {
    return sz_;
  }

};

const size_t DEFAULT_TABLE_SIZE = 10ULL;

template <typename Key,
          typename Value,
          typename Hash   = std::hash<Key>,
          typename Equal  = std::equal_to<Key>,
          typename Alloc  = std::allocator<std::pair<const Key, Value>>>

class UnorderedMap {
  template <typename, typename>
  friend class List;

public:

  using key_type        = Key;
  using mapped_type     = Value;
  using NodeType        = std::pair<const Key, Value>;
  using size_type       = size_t;
  using difference_type = std::ptrdiff_t;
  using hasher          = Hash;
  using key_equal       = Equal;
  using allocator_type  = Alloc;
  using reference       = NodeType&;
  using const_reference = const NodeType&;
  using pointer         = typename std::allocator_traits<Alloc>::pointer;
  using const_pointer   = typename std::allocator_traits<Alloc>::const_pointer;
  
private:
  
  struct HashNode {
    NodeType key_value;
    size_t hash = 0ULL;
    template <typename... Args>
    HashNode(Args&&... args) : key_value(std::forward<Args>(args)...) {}
  };

  using AllocTraits           = std::allocator_traits<Alloc>;

  using AllocPair             = typename AllocTraits::template rebind_alloc<NodeType>;
  using AllocPairTraits       = std::allocator_traits<AllocPair>;

  using AllocChainNode        = typename AllocTraits::template rebind_alloc<HashNode>;
  using AllocChainNodeTraits  = std::allocator_traits<AllocChainNode>;

  using ListStorage           = List<HashNode, AllocChainNode>;
  using ListIter              = typename ListStorage::iterator;
  using TableStorage          = std::vector<ListIter>;

  using ListNode              = typename ListStorage::ListNode;
  using AllocListNode         = typename ListStorage::AllocNode;
  using AllocListNodeTraits   = typename ListStorage::AllocNodeTraits;
  
  using BaseNode              = typename ListStorage::ListBaseNode;

  
  TableStorage table_;
  ListStorage list_;
  
  double max_load_factor_ = 1.337;
  
  [[no_unique_address]] Hash hasher_;
  [[no_unique_address]] Equal equal_;
  [[no_unique_address]] Alloc alloc_;
  [[no_unique_address]] AllocChainNode alloc_chain_node_;
  
public:
  
  UnorderedMap() : alloc_(), alloc_chain_node_(alloc_) {
    table_.assign(DEFAULT_TABLE_SIZE, list_.end());
  }
  
  UnorderedMap(const UnorderedMap& other) :
    list_(other.list_),
    max_load_factor_(other.max_load_factor_),
    hasher_(other.hasher_),
    equal_(other.equal_),
    alloc_(AllocTraits::select_on_container_copy_construction(other.alloc_)),
    alloc_chain_node_(alloc_)
  {
    table_.assign(other.table_.size(), list_.end());
    for (auto it = list_.begin(); it != list_.end(); ++it) {
      size_t bucket_index = it->hash % table_.size();
      if (table_[bucket_index] == list_.end()) {
        table_[bucket_index] = it;
      }
    }
  }
  
  UnorderedMap& operator=(const UnorderedMap& other) {
    if (this != &other) {
      UnorderedMap temp(other);
      swap(temp);
    }
    return *this;
  }
  
  UnorderedMap(UnorderedMap&& other) noexcept :
    table_(std::move(other.table_)),
    list_(std::move(other.list_)),
    max_load_factor_(other.max_load_factor_),
    hasher_(std::move(other.hasher_)),
    equal_(std::move(other.equal_)),
    alloc_(std::move(other.alloc_)),
    alloc_chain_node_(std::move(other.alloc_chain_node_))
  {}

  UnorderedMap& operator=(UnorderedMap&& other) {
    if (this != &other) {
      using POCMA = typename AllocTraits::propagate_on_container_move_assignment;
      if constexpr (POCMA::value) {
        alloc_ = std::move(other.alloc_);
        alloc_chain_node_ = AllocChainNode(alloc_);
        list_ = std::move(other.list_);
        table_ = std::move(other.table_);
        max_load_factor_ = other.max_load_factor_;
        hasher_ = std::move(other.hasher_);
        equal_ = std::move(other.equal_);
      } else {
        if (alloc_ == other.alloc_) {
          list_ = std::move(other.list_);
          table_ = std::move(other.table_);
          max_load_factor_ = other.max_load_factor_;
          hasher_ = std::move(other.hasher_);
          equal_ = std::move(other.equal_);
        } else {
          reserve(other.size());
          list_.clear();
          table_.assign(table_.size(), list_.end());
          for (auto it = other.begin(); it != other.end(); ++it) {
            emplace(std::move(const_cast<Key&>(it->first)), std::move(it->second));
          }
          other.clear();
        }
      }
    }
    return *this;
  }

  void swap(UnorderedMap& other) noexcept {
    using POCS = typename AllocTraits::propagate_on_container_swap;
    if constexpr (POCS::value) {
      std::swap(alloc_, other.alloc_);
      std::swap(alloc_chain_node_, other.alloc_chain_node_);
    }
    std::swap(table_, other.table_);
    std::swap(max_load_factor_, other.max_load_factor_);
    std::swap(hasher_, other.hasher_);
    std::swap(equal_, other.equal_);
    list_.swap(other.list_);
  }
  
  ~UnorderedMap() noexcept = default;

  size_t size()             const noexcept {
    return list_.size();
  }
  
  size_t empty()            const noexcept {
    return size() == 0ULL;
  }
  
  double load_factor()      const noexcept {
    return double(size()) / table_.size();
  }
  
  double max_load_factor()  const noexcept {
    return max_load_factor_;
  }

  void clear() noexcept {
    list_.clear();
    table_.assign(table_.size(), list_.end());
  }

  template <bool IsConst>
  class common_iterator {
    friend UnorderedMap;
  public:

    using iterator_category = std::forward_iterator_tag;
    using value_type        = UnorderedMap::NodeType;
    using pointer           = std::conditional_t<IsConst, const NodeType, NodeType>*;
    using reference         = std::conditional_t<IsConst, const NodeType, NodeType>&;
    using difference_type   = ptrdiff_t;
  
  private:

    using IterType = std::conditional_t<IsConst,
                                        typename ListStorage::const_iterator,
                                        ListIter>;
    IterType list_it_;
    
  public:

    common_iterator(const IterType& other_it) : list_it_(other_it) {}

    template <bool OtherIsConst, typename = std::enable_if_t<!OtherIsConst && IsConst>>
    common_iterator(const common_iterator<OtherIsConst>& other_it) noexcept :
      list_it_(other_it.list_it_)
    {}

    reference operator*() const noexcept {
      return (*list_it_).key_value;
    }
    
    pointer   operator->() const noexcept {
      return &(operator*());
    }
    
    common_iterator& operator++() noexcept {
      ++list_it_;
      return *this;
    }
    
    common_iterator operator++(int) noexcept {
      common_iterator temp(*this);
      ++(*this);
      return temp;
    }
    
    template<bool OtherIsConst> bool
    operator==(const common_iterator<OtherIsConst>& other) const noexcept {
      return list_it_ == other.list_it_;
    }
    
    template<bool OtherIsConst>
    bool operator!=(const common_iterator<OtherIsConst>& other) const noexcept {
      return list_it_ != other.list_it_;
    }
  
  };

  using iterator       = common_iterator<false>;
  using const_iterator = common_iterator<true>;

  iterator begin()              noexcept { return list_.begin(); }
  iterator end()                noexcept { return list_.end(); }
  const_iterator begin()  const noexcept { return list_.begin(); }
  const_iterator end()    const noexcept { return list_.end(); }
  const_iterator cbegin() const noexcept { return begin(); }
  const_iterator cend()   const noexcept { return end(); }

  typename ListStorage::const_iterator find_node(const Key& key) const {
    size_t bucket_index = hasher_(key) % table_.size();
    typename ListStorage::const_iterator start_of_chain(table_[bucket_index]);
    for (auto it = start_of_chain; it != list_.cend(); ++it) {
      if (it->hash % table_.size() != bucket_index) {
        break;
      }
      if (equal_(it->key_value.first, key)) {
        return it;
      }
    }
    return list_.cend();
  }

  iterator find(const Key& key) {
    const_iterator cit(static_cast<const UnorderedMap*>(this)->find(key));
    if (cit.list_it_ == list_.cend()) {
      return end();
    }
    return iterator(cit.list_it_.node_);
  }
  
  const_iterator find(const Key& key) const {
    auto result = find_node(key);
    return (result == list_.cend() ? cend() : result);
  }

  template <typename... Args>
  std::pair<iterator, bool> emplace(Args&&... args) {
    AllocPair alloc_pair(alloc_);
    AllocListNode alloc_list_node(alloc_chain_node_);
    ListNode* new_node = AllocListNodeTraits::allocate(alloc_list_node, 1);
    try {
      AllocPairTraits::construct(alloc_pair, &new_node->value.key_value, std::forward<Args>(args)...);
    } catch (...) {
      AllocListNodeTraits::deallocate(alloc_list_node, new_node, 1);
      throw;
    }
    const Key& key = new_node->value.key_value.first;

    iterator found_key = find(key);
    if (found_key != end()) {
      list_.DestroyNode(new_node);
      return {found_key, false};
    }

    if (load_factor() > max_load_factor()) {
      rehash(size() * 2 + 1);
    }
      
    new_node->value.hash = hasher_(key);
    size_t bucket_index = new_node->value.hash % table_.size();

    ListIter insert_pos = table_[bucket_index];
    BaseNode* insert_before_node = insert_pos.node_;
    BaseNode* prev_node = insert_before_node->prev;

    new_node->prev = prev_node;
    new_node->next = insert_before_node;
    prev_node->next = new_node;
    insert_before_node->prev = new_node;

    ++list_.sz_;
    ListIter inserted_iter(new_node);
    table_[bucket_index] = inserted_iter;

    return {inserted_iter, true};
  }

  std::pair<iterator, bool> insert(const_reference value) {
    return emplace(value);
  }
  
  template <typename U, typename V>
  std::pair<iterator, bool> insert(std::pair<U, V>&& p) {
    return emplace(std::move(p.first), std::move(p.second));
  }

  template<typename InputIterator>
  void insert(InputIterator first, InputIterator last) {
    for (; first != last; ++first) {
      insert(*first);
    }
  }
  
  void erase(const_iterator pos) {
    ListIter list_iter_to_erase(pos.list_it_.node_);
    BaseNode* node_to_erase = list_iter_to_erase.node_;

    size_t bucket_index = pos.list_it_->hash % table_.size();
    if (table_[bucket_index] == list_iter_to_erase) {
      ListIter next_it = std::next(list_iter_to_erase);
      if (next_it != list_.end() &&
          next_it->hash % table_.size() == bucket_index) {
        table_[bucket_index] = next_it;
      } else {
        table_[bucket_index] = list_.end();
      }
    }
    BaseNode* prev_node = node_to_erase->prev;
    BaseNode* next_node = node_to_erase->next;
    prev_node->next = next_node;
    next_node->prev = prev_node;
    list_.DestroyNode(static_cast<ListNode*>(node_to_erase));
    --list_.sz_;
  }
  
  void erase(const_iterator first, const_iterator last) {
    while (first != last) {
      auto current(first++);
      erase(current);
    }
  }

  void rehash(size_type new_size) {
    if (new_size < DEFAULT_TABLE_SIZE) {
      return;
    }
    ListStorage new_list;
    TableStorage new_table(new_size, new_list.end());

    auto cur = list_.begin();
    while (cur != list_.end()) {
      auto next_it = std::next(cur);
      BaseNode* node_to_move = cur.node_;
      node_to_move->prev->next = node_to_move->next;
      node_to_move->next->prev = node_to_move->prev;
      --list_.sz_;
      size_t bucket_index = static_cast<ListStorage::ListNode*>(node_to_move)->value.hash % new_size;
      ListIter insert_pos = new_table[bucket_index];
      BaseNode* insert_before_node = insert_pos.node_;
      node_to_move->prev = insert_before_node->prev;
      node_to_move->next = insert_before_node;
      insert_before_node->prev->next = node_to_move;
      insert_before_node->prev = node_to_move;
      ++new_list.sz_;
      new_table[bucket_index] = ListIter(node_to_move);
      cur = next_it;
    }
    table_ = std::move(new_table);
    list_ = std::move(new_list);
  }

  void reserve(size_t n) noexcept {
    size_t new_table_sz = static_cast<size_t>(double(n) / max_load_factor()) + 1;
    if (new_table_sz > size()) {
      rehash(new_table_sz);
    }
  }
  
  mapped_type& operator[](const key_type& key) {
    iterator it = find(key);
    if (it != end()) {
      return it->second;
    }
    return emplace(key, Value()).first->second;
  }

  mapped_type& operator[](key_type&& key) {
    iterator it = find(key);
    if (it != end()) {
      return it->second;
    }
    return emplace(std::forward<Key>(key), Value()).first->second;
  }
  
  mapped_type& at(const key_type& key) {
    iterator it(find(key));
    if (it == end()) {
      throw std::out_of_range("key not found");
    }
    return it->second;
  }
  
  const mapped_type& at(const key_type& key) const {
    const_iterator it(find(key));
    if (it == cend()) {
      throw std::out_of_range("key not found");
    }
    return it->second;
  }

};