#include <algorithm>
#include <cctype>
#include <iomanip>
#include <cstdint>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

class BigInteger {
friend class Rational;

private:

  static const int kBase = 1e9;
  bool sign;
  std::vector<int> number;
  
  static int CountLength(int x);
  static int GetSigns(const BigInteger& first, const BigInteger& second);
  static BigInteger Halve(BigInteger num);
  void Normalize();
  bool IsZero() const;

public:

  BigInteger();
  BigInteger(const BigInteger& other);
  BigInteger(BigInteger&& other) noexcept = default;
  BigInteger& operator=(const BigInteger& other) = default;
  BigInteger& operator=(BigInteger&& other) noexcept = default;
  BigInteger(long long x);
  BigInteger(const std::string& str);
  ~BigInteger();
  BigInteger& operator +=(const BigInteger& other);
  BigInteger& operator -=(const BigInteger& other);
  BigInteger& operator *=(const BigInteger& other);
  BigInteger& operator /=(const BigInteger& other);
  BigInteger& operator %=(const BigInteger& other);
  friend bool operator  <(const BigInteger& first, const BigInteger& second);
  friend bool operator  >(const BigInteger& first, const BigInteger& second);
  friend bool operator ==(const BigInteger& first, const BigInteger& second);
  friend bool operator !=(const BigInteger& first, const BigInteger& second);
  friend bool operator <=(const BigInteger& first, const BigInteger& second);
  friend bool operator >=(const BigInteger& first, const BigInteger& second);
  explicit operator int()     const;
  explicit operator bool()    const;
  explicit operator double()  const;
  std::string toString()      const;
  BigInteger  operator -() const;
  BigInteger& operator++();
  BigInteger  operator++(int);
  BigInteger& operator--();
  BigInteger  operator--(int);
  friend std::ostream& operator<<(std::ostream& os, const BigInteger& num);
  friend std::istream& operator>>(std::istream& is, BigInteger& num);
  static BigInteger Abs(const BigInteger& value);
  static BigInteger GCD(const BigInteger& first, const BigInteger& second);
  static BigInteger LCM(const BigInteger& first, const BigInteger& second);
  static BigInteger Pow(const BigInteger& base, size_t exp);
  static BigInteger ModPow(const BigInteger& base,
                           const BigInteger& exp,
                           const BigInteger& mod);
  static BigInteger Sqrt(const BigInteger& value);
  static std::pair<BigInteger, BigInteger> DivMod(const BigInteger& dividend,
                                                  const BigInteger& divisor);
};

int BigInteger::CountLength(int x) {
  if (x == 0) {
    return 1;
  }
  int x_length = 0;
  while (x > 0) {
    ++x_length;
    x /= 10;
  }
  return x_length;
}

int BigInteger::GetSigns(const BigInteger& first, const BigInteger& second) {
  int first_sign = (first.sign ? 1 : 0);
  int second_sign = (second.sign ? 1 : 0);
  return first_sign * 10 + second_sign;
}

BigInteger BigInteger::Halve(BigInteger num) {
  bool is_even;
  for (int i = int(num.number.size() - 1); i > -1; ++i) {
    is_even = (num.number[i] % 2 == 0);
    num.number[i] /= 2;
    if (!is_even && i != 0) {
      num.number[i - 1] += kBase;
    }
  }
  num.Normalize();
  return num;
}

void BigInteger::Normalize() {
  while (number.size() > 1 && number.back() == 0) {
    number.pop_back();
  }
  if (IsZero()) {
    sign = true;
  }
}

bool BigInteger::IsZero() const {
  return (number.size() == 1 && number[0] == 0);
}

BigInteger::BigInteger() :
  sign(true)
{
  number = {0};
}

BigInteger::BigInteger(const BigInteger& other) :
  sign(other.sign)
{
  number = other.number;
}

BigInteger::BigInteger(long long x) :
  sign(x >= 0)
{
  if (x == 0) {
    number.push_back(0);
    return;
  }
  unsigned long long x_positive = 0;
  if (x >= 0) {
    x_positive = static_cast<unsigned long long>(x);
  } else {
    x_positive = static_cast<unsigned long long>(-(x + 1)) + 1ULL;
  }
  while (x_positive > 0) {
    number.push_back(static_cast<int>(x_positive % static_cast<unsigned long long>(kBase)));
    x_positive /= static_cast<unsigned long long>(kBase);
  }
  Normalize();
}

BigInteger::BigInteger(const std::string& input) {
  if (input.empty()) {
    throw std::invalid_argument("empty string");
  }

  size_t start_pos = 0;
  sign = true;
  if (input[0] == '-' || input[0] == '+') {
    sign = (input[0] != '-');
    start_pos = 1;
  }

  if (start_pos == input.size()) {
    throw std::invalid_argument("sign without digits");
  }

  for (size_t i = start_pos; i < input.size(); ++i) {
    if (!std::isdigit(static_cast<unsigned char>(input[i]))) {
      throw std::invalid_argument("invalid character in input");
    }
  }

  for (size_t i = input.size(); i > start_pos;) {
    size_t chunk_start = (i >= 9 ? i - 9 : 0);
    if (chunk_start < start_pos) {
      chunk_start = start_pos;
    }
    int resulting_digit = std::stoi(input.substr(chunk_start, i - chunk_start));
    number.push_back(resulting_digit);
    i = chunk_start;
  }
  Normalize();
}

BigInteger::~BigInteger() = default;

BigInteger operator +(BigInteger first, BigInteger second) {
  first += second;
  return first;
}

BigInteger operator -(BigInteger first, BigInteger second) {
  first -= second;
  return first;
}

BigInteger operator *(BigInteger first, BigInteger second) {
  first *= second;
  return first;
}

BigInteger operator /(BigInteger first, BigInteger second) {
  first /= second;
  return first;
}

BigInteger operator %(BigInteger first, BigInteger second) {
  first %= second;
  return first;
}

BigInteger& BigInteger::operator +=(const BigInteger& other) {
  if (other.IsZero()) {
    return *this;
  }
  switch (BigInteger::GetSigns(*this, other)) {
    case 0: {
      BigInteger other_positive(other);
      other_positive.sign = true;
      sign = true;
      *this += other_positive;
      sign = false;
      return *this;
    }
    case 10: {
      BigInteger other_positive(other);
      other_positive.sign = true;
      *this -= other_positive;
      return *this;
    }
    case 1: {
      sign = true;
      *this -= other;
      sign = !sign;
      Normalize();
      return *this;
    }
  }
  BigInteger subtrahend(other);
  size_t max_length = std::max(number.size(), other.number.size()) + 1;
  std::vector<int> result(max_length);
  number.resize(max_length);
  subtrahend.number.resize(max_length);
  for (size_t i = 0; i < max_length; ++i) {
    result[i] = number[i] + subtrahend.number[i];
  }
  for (size_t i = 0; i < max_length; ++i) {
    while (result[i] >= kBase) {
      result[i] -= kBase;
      ++result[i + 1];
    }
    number[i] = result[i];
  }
  Normalize();
  return *this;
}

BigInteger& BigInteger::operator -=(const BigInteger& other) {
  if (other.IsZero()) {
    return *this;
  }
  switch (BigInteger::GetSigns(*this, other)) {
    case 0:
    case 10: {
      BigInteger other_positive(other);
      other_positive.sign = true;
      *this += other_positive;
      return *this;
    }
    case 1: {
      sign = true;
      *this += other;
      sign = !sign;
      return *this;
    }
  }
  BigInteger subtrahend(other);
  if (*this < other) {
    sign = false;
    std::swap(number, subtrahend.number);
  }
  size_t max_length = std::max(number.size(), other.number.size());
  std::vector<int> result(max_length);
  number.resize(max_length);
  subtrahend.number.resize(max_length);

  for (size_t i = 0; i < max_length; ++i) {
    result[i] = number[i] - subtrahend.number[i];
  }
  for (size_t i = 0; i < max_length; ++i) {
    while (result[i] < 0) {
      result[i] += kBase;
      --result[i + 1];
    }
    number[i] = result[i];
  }
  Normalize();
  return *this;
}

BigInteger& BigInteger::operator *=(const BigInteger& other) {
  if (IsZero()) {
    return *this;
  }
  if (other.IsZero()) {
    number = {0};
    sign = true;
    return *this;
  }
  bool sign_result = (sign == other.sign);
  size_t this_length = number.size();
  size_t other_length = other.number.size();
  size_t max_possible_length = this_length + other_length + 1;
  number.resize(max_possible_length);
  int64_t mul;
  std::vector<int64_t> result(max_possible_length, 0);
  for (size_t i = 0; i < this_length; ++i) {
    for (size_t j = 0; j < other_length; ++j) {
      mul = static_cast<int64_t>(number[i]) * other.number[j];
      result[i + j] += mul;
      if (result[i + j] >= kBase) {
        result[i + j + 1] += result[i + j] / kBase;
        result[i + j] %= kBase;
      }
    }
  }
  for (size_t i = 0; i < max_possible_length; ++i) {
    if (result[i] >= kBase) {
      result[i + 1] += result[i] / kBase;
      result[i] %= kBase; 
    }
    number[i] = result[i]; 
  }
  Normalize();
  sign = sign_result;
  return *this;
}

BigInteger& BigInteger::operator /=(const BigInteger& other) {
  if (other.IsZero()) {
    throw std::invalid_argument("division by zero");
  }

  BigInteger copy(other);
  bool sign_result = (sign == copy.sign);
  copy.sign = true;
  sign = true;
  if (*this < copy) {
    number = {0};
    sign = true;
    return *this;
  }
  if (*this == copy) {
    number = {1};
    sign = sign_result;
    return *this;
  }
  BigInteger quotient;
  BigInteger remainder(*this);
  BigInteger scaled_divisor(copy);
  BigInteger product;

  size_t this_sz = number.size();
  size_t other_sz = copy.number.size();
  scaled_divisor.number.insert(scaled_divisor.number.begin(), this_sz - other_sz, 0);
  quotient.number.resize(this_sz - other_sz + 1);
  for (size_t i = this_sz - other_sz + 1; i > 0; --i) {
    int left = 0;
    int right = kBase - 1;
    int best = 0;
    while (left <= right) {
      int mid = (left + right) / 2;
      product = scaled_divisor * BigInteger(mid);
      if (product <= remainder) {
        best = mid;
        left = mid + 1;
      } else {
        right = mid - 1;
      }
    }
    quotient.number[i - 1] = best;
    remainder -= (scaled_divisor * BigInteger(best));
    scaled_divisor.number.erase(scaled_divisor.number.begin());
  }
  quotient.Normalize();
  quotient.sign = sign_result;
  *this = quotient;
  return *this;
}

BigInteger& BigInteger::operator %=(const BigInteger& other) {
  if (other.IsZero()) {
    throw std::invalid_argument("modulo by zero");
  }

  auto quotient_remainder = BigInteger::DivMod(*this, other);
  *this = quotient_remainder.second;
  return *this;
}

bool operator  <(const BigInteger& first, const BigInteger& second) {
  if (first.sign != second.sign) {
    return first.sign == false;
  }
  if (first.number.size() != second.number.size()) {
    return (first.number.size() < second.number.size()) xor !first.sign;
  }
  for (int i = int(first.number.size() - 1); i > -1; --i) {
    if (first.number[i] != second.number[i]) {
      return (first.number[i] < second.number[i]) xor !first.sign;
    }
  }
  return false;
}

bool operator  >(const BigInteger& first, const BigInteger& second) {
  return second < first;
}

bool operator ==(const BigInteger& first, const BigInteger& second) {
  return (first.sign == second.sign &&
          first.number == second.number);
}

bool operator !=(const BigInteger& first, const BigInteger& second) {
  return !(first == second);
}

bool operator <=(const BigInteger& first, const BigInteger& second) {
  return !(first > second);
}

bool operator >=(const BigInteger& first, const BigInteger& second) {
  return !(first < second);
}

BigInteger::operator int() const {
  long long value = 0;
  for (int i = static_cast<int>(number.size()) - 1; i >= 0; --i) {
    if (value > (std::numeric_limits<long long>::max() - number[i]) / kBase) {
      return sign ? std::numeric_limits<int>::max()
                  : std::numeric_limits<int>::min();
    }
    value = value * kBase + number[i];
  }

  if (!sign) {
    value = -value;
  }

  if (value > std::numeric_limits<int>::max()) {
    return std::numeric_limits<int>::max();
  }
  if (value < std::numeric_limits<int>::min()) {
    return std::numeric_limits<int>::min();
  }
  return static_cast<int>(value);
}

BigInteger::operator bool() const {
  return !IsZero();
}

BigInteger::operator double() const {
  double result = 0.0;
  double base_power = 1.0;
  for (size_t i = 0; i < number.size(); ++i) {
    result += number[i] * base_power;
    base_power *= kBase;
  }
  return sign ? result : -result;
}

std::string BigInteger::toString() const {
  std::ostringstream oss;
  if (!sign && !IsZero()) {
    oss << "-";
  }
  oss << number.back();
  for (int i = int(number.size()) - 2; i > -1; --i) {
    oss << std::setw(9) << std::setfill('0') << number[i];
  }
  return oss.str();
}

BigInteger  BigInteger::operator  -() const {
  BigInteger copy(*this);
  if (!IsZero()) {
    copy.sign = !copy.sign;
  }
  return copy;
}

BigInteger& BigInteger::operator ++() {
  *this += 1;
  return *this;
}

BigInteger  BigInteger::operator ++(int) {
  BigInteger copy(*this);
  ++*this;
  return copy;
}

BigInteger& BigInteger::operator --() {
  *this -= 1;
  return *this;
}

BigInteger  BigInteger::operator --(int) {
  BigInteger copy(*this);
  --*this;
  return copy;
}

BigInteger operator "" _bi(unsigned long long num) {
  return BigInteger(static_cast<long long>(num)); 
}

BigInteger operator "" _bi(const char* num, size_t) {
  return BigInteger(static_cast<std::string>(num)); 
}

std::ostream& operator<<(std::ostream& os, const BigInteger& num) {
  os << num.toString();
  return os;
}

std::istream& operator>>(std::istream& is, BigInteger& num) {
  num.number.clear();
  std::string input;
  is >> input;
  num = BigInteger(input);
  return is;
};

BigInteger BigInteger::Abs(const BigInteger& value) {
  BigInteger result(value);
  result.sign = true;
  result.Normalize();
  return result;
}

BigInteger BigInteger::Pow(const BigInteger& base, size_t exp) {
  BigInteger result(1);
  BigInteger power(base);
  size_t cur_exp = exp;
  while (cur_exp > 0) {
    if ((cur_exp & 1U) != 0U) {
      result *= power;
    }
    cur_exp >>= 1U;
    if (cur_exp > 0) {
      power *= power;
    }
  }
  return result;
}

BigInteger BigInteger::ModPow(const BigInteger& base,
                              const BigInteger& exp,
                              const BigInteger& mod) {
  if (mod.IsZero()) {
    throw std::invalid_argument("ModPow modulo by zero");
  }
  if (!exp.sign) {
    throw std::invalid_argument("ModPow negative exponent");
  }

  BigInteger modulus = BigInteger::Abs(mod);
  if (modulus == BigInteger(1)) {
    return BigInteger(0);
  }

  BigInteger result(1);
  result %= modulus;

  BigInteger base_mod = base % modulus;
  if (!base_mod.sign && !base_mod.IsZero()) {
    base_mod += modulus;
  }

  BigInteger exponent(exp);
  while (!exponent.IsZero()) {
    if (exponent.number[0] % 2 == 1) {
      result *= base_mod;
      result %= modulus;
      if (!result.sign && !result.IsZero()) {
        result += modulus;
      }
    }
    exponent = BigInteger::Halve(exponent);
    base_mod *= base_mod;
    base_mod %= modulus;
    if (!base_mod.sign && !base_mod.IsZero()) {
      base_mod += modulus;
    }
  }

  return result;
}

BigInteger BigInteger::Sqrt(const BigInteger& value) {
  if (!value.sign && !value.IsZero()) {
    throw std::invalid_argument("square root of negative value");
  }

  BigInteger target = BigInteger::Abs(value);
  if (target.IsZero()) {
    return BigInteger(0);
  }

  BigInteger left(0);
  BigInteger right(target);
  BigInteger answer(0);
  BigInteger one(1);

  while (left <= right) {
    BigInteger mid = BigInteger::Halve(left + right);
    BigInteger square = mid * mid;
    if (square <= target) {
      answer = mid;
      left = mid + one;
    } else {
      if (mid.IsZero()) {
        break;
      }
      right = mid - one;
    }
  }

  return answer;
}

std::pair<BigInteger, BigInteger> BigInteger::DivMod(const BigInteger& dividend,
                                                     const BigInteger& divisor) {
  if (divisor.IsZero()) {
    throw std::invalid_argument("division by zero");
  }

  BigInteger quotient(dividend);
  quotient /= divisor;

  BigInteger remainder(dividend);
  remainder -= quotient * divisor;
  remainder.Normalize();

  return {quotient, remainder};
}

BigInteger BigInteger::GCD(const BigInteger& first, const BigInteger& second) {
  BigInteger copy1 = BigInteger::Abs(first);
  BigInteger copy2 = BigInteger::Abs(second);

  if (copy1.IsZero()) {
    return copy2;
  }
  if (copy2.IsZero()) {
    return copy1;
  }

  while (!copy1.IsZero() && !copy2.IsZero()) {
    if (copy1 > copy2) {
      copy1 %= copy2;
      copy1.Normalize();
    } else {
      copy2 %= copy1;
      copy2.Normalize();
    }
  }
  return copy1 + copy2;
}

BigInteger BigInteger::LCM(const BigInteger& first, const BigInteger& second) {
  if (first.IsZero() || second.IsZero()) {
    return BigInteger(0);
  }

  BigInteger lhs = BigInteger::Abs(first);
  BigInteger rhs = BigInteger::Abs(second);
  BigInteger gcd = BigInteger::GCD(lhs, rhs);

  BigInteger result = lhs / gcd;
  result *= rhs;
  result.sign = true;
  result.Normalize();
  return result;
}


/////////////////////////////////////////////////////////


class Rational {

private:

  BigInteger numer;
  BigInteger denom;
  bool sign;

  void Reduce();
  void FixSign();
  static void BringToCommonDenom(Rational& first, Rational& second);
  static int GetSigns(const Rational& first, const Rational& second);
  bool IsZero() const;

public:

  static inline const BigInteger kUnit = 1_bi;
  static inline const BigInteger kZero = 0_bi;
  Rational();
  Rational(int num);
  Rational(const BigInteger& num, const BigInteger& den = Rational::kUnit);
  Rational(const Rational& other);
  virtual ~Rational();
  Rational& operator +=(const Rational& other);
  Rational& operator -=(const Rational& other);
  Rational& operator *=(const Rational& other);
  Rational& operator /=(const Rational& other);
  friend bool operator  <(const Rational& first, const Rational& second);
  friend bool operator  >(const Rational& first, const Rational& second);
  friend bool operator ==(const Rational& first, const Rational& second);
  friend bool operator !=(const Rational& first, const Rational& second);
  friend bool operator <=(const Rational& first, const Rational& second);
  friend bool operator >=(const Rational& first, const Rational& second);
  Rational operator-() const;
  std::string toString() const;
  std::string asDecimal(size_t precision = 0) const;
  explicit operator double() const;
};

void Rational::Reduce() {
  if (numer == kZero) {
    denom = kUnit;
    sign = true;
    return;
  }
  BigInteger gcd = BigInteger::GCD(numer, denom);
  if (gcd == kUnit) {
    return;
  }
  numer /= gcd;
  denom /= gcd;
}

void Rational::FixSign() {
  if (!numer.sign) {
    numer.sign = true;
    sign = !sign;
  }
  if (!denom.sign) {
    denom.sign = true;
    sign = !sign;
  }
}

void Rational::BringToCommonDenom(Rational& first, Rational& second) {
  BigInteger common_denom = BigInteger::LCM(first.denom, second.denom);
  first.numer *= (common_denom / first.denom);
  second.numer *= (common_denom / second.denom);
  first.denom = second.denom = common_denom;
}

int Rational::GetSigns(const Rational& first, const Rational& second) {
  int first_sign = (first.sign ? 1 : 0);
  int second_sign = (second.sign ? 1 : 0);
  return first_sign * 10 + second_sign;
}

bool Rational::IsZero() const {
  return numer.IsZero();
}

Rational::Rational() :
  numer(kZero),
  denom(kUnit),
  sign(true)
{}

Rational::Rational(int num) :
  denom(kUnit),
  sign(num >= 0)
{
  numer = BigInteger(sign ? num : -num);
}

Rational::Rational(const BigInteger& num, const BigInteger& den) :
  numer(num),
  denom(den),
  sign(num.sign == den.sign)
{
  if (den == kZero) {
    throw std::invalid_argument("Rational: denominator must not be zero");
  }
  numer.sign = true;
  denom.sign = true;
  Reduce();
}

Rational::Rational(const Rational& other) :
  numer(other.numer),
  denom(other.denom),
  sign(other.sign)
{}

Rational::~Rational() = default;

Rational operator +(Rational first, Rational second) {
  first += second;
  return first;
}

Rational operator -(Rational first, Rational second) {
  first -= second;
  return first;
}

Rational operator *(Rational first, Rational second) {
  first *= second;
  return first;
}

Rational operator /(Rational first, Rational second) {
  first /= second;
  return first;
}

Rational& Rational::operator +=(const Rational& other) {
  switch (Rational::GetSigns(*this, other)) {
    case 0: {
      Rational other_positive(other);
      other_positive.sign = true;
      sign = true;
      *this += other_positive;
      sign = false;
      return *this;
    }
    case 10: {
      Rational other_positive(other);
      other_positive.sign = true;
      *this -= other_positive;
      return *this;
    }
    case 1: {
      sign = true;
      *this -= other;
      sign = !sign;
      return *this;
    }
  }
  Rational other_copy(other);
  Rational::BringToCommonDenom(*this, other_copy);
  other_copy.numer.sign = other.sign;
  numer += other_copy.numer;
  FixSign();
  Reduce();
  return *this;
}

Rational& Rational::operator -=(const Rational& other) {
  switch (Rational::GetSigns(*this, other)) {
    case 0:
    case 10: {
      Rational other_positive(other);
      other_positive.sign = true;
      *this += other_positive;
      return *this;
    }
    case 1: {
      sign = true;
      *this += other;
      sign = !sign;
      return *this;
    }
  }
  Rational other_copy(other);
  Rational::BringToCommonDenom(*this, other_copy);
  other_copy.numer.sign = other.sign;
  numer -= other_copy.numer;
  FixSign();
  Reduce();
  return *this;
}

Rational& Rational::operator *=(const Rational& other) {
  if (numer == kZero) {
    return *this;
  }
  if (other.numer == kZero) {
    numer = kZero;
    sign = true;
    return *this;
  }
  sign = (sign == other.sign);
  numer *= other.numer;
  denom *= other.denom;
  Reduce();
  return *this;
}

Rational& Rational::operator /=(const Rational& other) {
  if (other.numer == kZero) {
    throw std::invalid_argument("Rational: division by zero");
  }
  if (numer == kZero) {
    return *this;
  }

  sign = (sign == other.sign);
  numer *= other.denom;
  denom *= other.numer;
  Reduce();
  return *this;
}

bool operator  <(const Rational& first, const Rational& second) {
  if (first.sign != second.sign) {
    return first.sign == false;
  }
  return first.numer * second.denom < first.denom * second.numer;
}

bool operator  >(const Rational& first, const Rational& second) {
  return second < first;
}

bool operator ==(const Rational& first, const Rational& second) {
  return !(first != second);
}

bool operator !=(const Rational& first, const Rational& second) {
  return (first < second || second < first);
}

bool operator <=(const Rational& first, const Rational& second) {
  return !(first > second);
}

bool operator >=(const Rational& first, const Rational& second) {
  return !(first < second);
}

Rational Rational::operator-() const {
  Rational copy(*this);
  if (!IsZero()) {
    copy.sign = !copy.sign;
  }
  return copy;
}

std::string Rational::toString() const {
  std::string res;
  if (!sign && !IsZero()) {
    res.push_back('-');
  }
  res += numer.toString();
  if (denom != kUnit) {
    res.push_back('/');
    res += denom.toString();
  }
  return res;
}

std::string Rational::asDecimal(size_t precision) const {
  BigInteger remainder(numer);
  std::string result;
  if (!sign) {
    result.push_back('-');
  }
  BigInteger int_part = remainder / denom;
  result += int_part.toString();
  remainder -= denom * int_part;
  if (remainder == kZero || precision == 0) {
    return result;
  }
  result.push_back('.');
  BigInteger ten(10);
  for (size_t i = 0; i < precision; ++i) {
    remainder *= ten;
    int_part = remainder / denom;
    result += int_part.toString();
    remainder -= denom * int_part;
    if (remainder == kZero) {
      break;
    }
  }
  return result;
}

Rational::operator double() const {
  double num = static_cast<double>(numer);
  double den = static_cast<double>(denom);
  num /= den;
  return (sign ? num : -num);
}