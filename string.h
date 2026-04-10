#include <algorithm>
#include <cctype>
#include <cstring>
#include <iostream>

class String {

private:

  size_t sz;
  size_t cap;
  char* str;

public:

  // Конструкторы и деструктор
  String();
  String(size_t length);
  String(const char* cstr);
  String(size_t n, char c);
  String(const String& other);
  String(String&& other) noexcept;
  String(char* cstr, bool);
  ~String();

  // Операторы присваивания и сравнения
  String& operator=(const String& other);
  String& operator=(String&& other) noexcept;
  friend bool operator==(const String& s1, const String& s2);
  friend bool operator!=(const String& s1, const String& s2);
  friend bool operator <(const String& s1, const String& s2);
  friend bool operator >(const String& s1, const String& s2);
  friend bool operator<=(const String& s1, const String& s2);
  friend bool operator>=(const String& s1, const String& s2);

  // Операторы доступа и изменения
  char& operator[](size_t index);
  const char& operator[](size_t index) const;
  String& operator+=(const String& other);
  String& operator+=(char c);

  // Операторы сложения и ввода / вывода в поток
  friend String operator+(const String& other, char c);
  friend String operator+(char c, const String& other);
  friend String operator+(const String& s1, const String& s2);
  friend String unique_operator_plus(const String& other, char c, bool at_begin);
  friend std::ostream& operator<<(std::ostream& os, const String& str);
  friend std::istream& operator>>(std::istream& is, String& str);

  // Методы получения информации о строке
  size_t length() const;                            // Длина без '\0'
  size_t size() const;                              // Размер в байтах
  size_t capacity() const;                          // Выделенная память без '\0'
  bool empty() const;                               // Проверка на пустую строку

  // Методы модификации строки
  void clear();                                     // Очистка
  void SetCapacity(size_t new_cap);                 // Изменить емкость
  void reserve(size_t new_cap);                     // Зарезервировать емкость
  void resize(size_t new_size);                     // Изменить размер
  void shrink_to_fit();                             // Освобождение ненужной памяти
  void push_back(char c);                           // Добавить char
  void pop_back();                                  // Удалить последний символ

  // Методы доступа к символам
  char& front();                                    // Доступ к первому символу
  char& back();                                     // Доступ к последнему символу
  const char& front() const;                        // Доступ к первому символу для констант
  const char& back() const;                         // Доступ к последнему символу для констант

  // Методы поиска и получения подстроки
  size_t find(const String& substring) const;       // Ищет с начала строки
  size_t rfind(const String& substring) const;      // Ищет с конца строки
  size_t ufind(bool from_begin, const String& substr) const; // Универсальный поиск
  String substr(size_t start, size_t count) const;  // Срез строки

  // Методы доступа к данным
  char* begin();                                    // Итератор на начало
  char* end();                                      // Итератор на конец
  const char* begin() const;                        // Итератор на начало для констант
  const char* end() const;                          // Итератор на конец для констант
  const char* c_str() const;                        // C-style строка
  char* data();                                     // Указатель на 1 символ
  const char* data() const;                         // Указатель на 1 символ для констант
};

String::String() :
  String(static_cast<size_t>(0))
{}
String::String(size_t length) :
  sz(length),
  cap(length + 1),
  str(new char[cap])
{
  str[sz] = '\0';
}
String::String(const char* cstr) :
  String(strlen(cstr))
{
  strcpy(str, cstr);
}
String::String(size_t length, char c) :
  String(length)
{
  std::fill(str, str + length, c);
}
String::String(const String& other) :
  String(other.sz)
{
  memcpy(str, other.str, sz + 1);
}
String::String(String&& other) noexcept :
  sz(other.sz),
  cap(other.cap),
  str(other.str)
{
  other.sz = 0;
  other.cap = 0;
  other.str = nullptr;
}
String::String(char* cstr, bool) :
  sz(strlen(cstr)),
  cap(sz + 1),
  str(cstr)
{}
String::~String() {
  delete[] str;
}

String& String::operator=(const String& other) {
  if (this == &other) { return *this; }
  if (cap < other.sz + 1) {
    delete[] str;
    cap = other.cap;
    str = new char[cap];
  }
  sz = other.sz;
  memcpy(str, other.str, sz + 1);
  return *this;
}
String& String::operator=(String&& other) noexcept {
  if (this == &other) {
    return *this;
  }
  delete[] str;
  sz = other.sz;
  cap = other.cap;
  str = other.str;
  other.sz = 0;
  other.cap = 0;
  other.str = nullptr;
  return *this;
}
bool operator<(const String& s1, const String& s2) {
  return strcmp(s1.str, s2.str) < 0;
}
bool operator>(const String& s1, const String& s2) {
  return s2 < s1;
}
bool operator==(const String& s1, const String& s2) {
  if (s1.size() != s2.size()) {
    return false;
  }
  return strcmp(s1.str, s2.str) == 0;
}
bool operator!=(const String& s1, const String& s2) {
  return !(s1 == s2);
}
bool operator<=(const String& s1, const String& s2) {
  return !(s1 > s2);
}
bool operator>=(const String& s1, const String& s2) {
  return !(s1 < s2);
}

char& String::operator[](size_t index) {
  return str[index];
}
const char& String::operator[](size_t index) const {
  return str[index];
}
String& String::operator+=(const String& other) {
  if (sz + other.sz >= cap) {
    size_t new_cap = cap;
    while (new_cap <= sz + other.sz) {
      new_cap *= 2;
    }
    SetCapacity(new_cap);
  }
  memcpy(str + sz, other.str, other.sz + 1);
  sz += other.sz;
  return *this;
}
String& String::operator+=(char c) {
  if (sz + 1 >= cap) {
    SetCapacity(cap * 2);
  }
  str[sz] = c;
  str[sz + 1] = '\0';
  ++sz;
  return *this;
}

String operator+(const String& other, char c) {
  return unique_operator_plus(other, c, false);
}
String operator+(char c, const String& other) {
  return unique_operator_plus(other, c, true);
}
String unique_operator_plus(const String& other, char c, bool at_begin) {
  char* copy = new char[other.sz + 1 + 1];
  if (at_begin) {
    strcpy(copy + 1, other.str);
    copy[0] = c;
  } else {
    strcpy(copy, other.str);
    copy[other.sz] = c;
    copy[other.sz + 1] = '\0';
  }
  String result(copy);
  delete[] copy;
  return result;
}
String operator+(String& s1, String& s2) {
  String copy(s1);
  copy += s2;
  return copy;
}
String operator+(const String& s1, const String& s2) {
  String copy(s1);
  copy += s2;
  return copy;
}
std::ostream& operator<<(std::ostream& os, const String& str) {
  if (str.str != nullptr) {
    os << str.str;
  }
  return os;
}
std::istream& operator>>(std::istream& is, String& str) {
  delete[] str.str;
  str.cap = 16;
  str.str = new char[str.cap];
  str.sz = 0;

  is >> std::ws;
  char c;
  while (is.get(c)) {
    if (std::isspace(static_cast<unsigned char>(c))) {
      break;
    }
    if (str.sz + 1 >= str.cap) {
      str.SetCapacity(str.cap * 2);
    }
    str.str[str.sz++] = c;
  }
  str.str[str.sz] = '\0';
  return is;
}

size_t String::length() const {
  return sz;
}
size_t String::size() const {
  return sizeof(char) * sz;
}
size_t String::capacity() const {
  return cap - 1;
}
bool String::empty() const {
  return sz == 0;
}

void String::push_back(char c) {
  *this += c;
}
void String::pop_back() {
  if (sz == 0) {
    return;
  }
  str[sz - 1] = '\0';
  --sz;
}
void String::clear() {
  sz = 0;
  str[0] = '\0'; 
}
void String::reserve(size_t new_cap) {
  if (new_cap + 1 > cap) {
    SetCapacity(new_cap + 1);
  }
}
void String::resize(size_t new_size) {
  if (new_size + 1 > cap) {
    SetCapacity(new_size + 1);
  }
  if (new_size > sz) {
    std::fill(str + sz, str + new_size, '\0');
  }
  sz = new_size;
  str[sz] = '\0';
}
void String::shrink_to_fit() {
  SetCapacity(sz + 1);
}
void String::SetCapacity(size_t new_cap) {
  if (new_cap < sz + 1) {
    new_cap = sz + 1;
  }
  if (new_cap == cap) {
    return;
  }
  char* new_str = new char[new_cap];
  memcpy(new_str, str, sz + 1);
  delete[] str;
  cap = new_cap;
  str = new_str;
}

char& String::front() {
  return str[0];
}
char& String::back() {
  return str[sz - 1];
}
const char& String::front() const {
  return str[0];
}
const char& String::back() const {
  return str[sz - 1];
}

size_t String::find(const String& substr) const {
  return ufind(true, substr);
}
size_t String::rfind(const String& substr) const {
  return ufind(false, substr);
}
size_t String::ufind(bool from_begin, const String& substr) const {
  if (substr.sz == 0) {
    return from_begin ? 0 : sz;
  }
  if (substr.sz > sz) {
    return length();
  }

  if (from_begin) {
    for (size_t i = 0; i + substr.sz <= sz; ++i) {
      bool flag = true;
      for (size_t j = 0; j < substr.sz; ++j) {
        if (str[i + j] != substr.str[j]) {
          flag = false;
          break;
        }
      }
      if (flag) {
        return i;
      }
    }
  } else {
    for (size_t i = sz - substr.sz + 1; i > 0; --i) {
      size_t idx = i - 1;
      bool flag = true;
      for (size_t j = 0; j < substr.sz; ++j) {
        if (str[idx + j] != substr.str[j]) {
          flag = false;
          break;
        }
      }
      if (flag) {
        return idx;
      }
    }
  }

  return length();
}
String String::substr(size_t start, size_t count) const {
  char* substr = new char[count + 1];
  memcpy(substr, str + start, count);
  substr[count] = '\0';
  return String(substr, true);
}

char* String::begin() {
  return str;
}
char* String::end() {
  return (str == nullptr ? nullptr : str + sz);
}
const char* String::begin() const {
  return str;
}
const char* String::end() const {
  return (str == nullptr ? nullptr : str + sz);
}
const char* String::c_str() const {
  return str;
}
char* String::data() {
  return str;
}
const char* String::data() const {
  return str;
}