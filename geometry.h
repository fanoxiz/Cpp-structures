#include <cmath>
#include <iostream>
#include <vector>

struct Point {
  double x;
  double y;

  Point();
  Point(double x, double y);
  Point(const Point& other) = default;
  Point& operator=(const Point& other) = default;
};

class Line {
  friend struct Tools;
  friend bool operator==(const Line& first, const Line& second);
protected:
  double a;
  double b;
  double c;
public:
  Line(const Line& other);
  Line(double a, double b, double c);
  Line(double k, double b);
  Line(const Point& p1, const Point& p2);
  Line(const Point& p1, double k);
};

class Shape {
public:
  virtual double perimeter() const = 0;
  virtual double area() const = 0;
  bool operator==(const Shape& other) const;
  bool isCongruentTo(const Shape& other) const;
  bool isSimilarTo(const Shape& other) const;
  virtual bool containsPoint(const Point& p) const = 0;
  virtual void rotate(const Point& center, double angle) = 0;
  virtual void reflect(const Point& center) = 0;
  virtual void reflect(const Line& axis) = 0;
  virtual void scale(const Point& center, double coefficient) = 0;
  virtual ~Shape() = default;
};

class Polygon   :   public Shape      {
  friend class Shape;
protected:
  std::vector<Point> vertices;
public:
  Polygon(const Polygon& other);
  Polygon(const std::vector<Point>& points);
  template<typename... Points> Polygon(const Points&... points);
  Polygon& operator=(const Polygon& other) = default;

  size_t verticesCount() const;
  std::vector<Point> getVertices() const;
  bool isConvex() const;
  double perimeter() const override;
  double area() const override;
  bool containsPoint(const Point& p) const override;
  void rotate(const Point& center, double angle) override;
  void reflect(const Point& center) override;
  void reflect(const Line& axis) override;
  void scale(const Point& center, double coefficient) override;
};

class Ellipse   :   public Shape      {
  friend class Shape;
protected:
  Point focus1;
  Point focus2;
  double dist;
public:
  Ellipse(const Ellipse& other);
  Ellipse(const Point& f1, const Point& f2, double distance);
  Ellipse(const Point& center, double radius);
  Ellipse& operator=(const Ellipse& other) = default;

  std::pair<Point, Point> focuses() const;
  std::pair<Line, Line> directrices() const;
  double eccentricity() const;
  Point center() const;
  double perimeter() const override;
  double area() const override;
  bool containsPoint(const Point& p) const override;
  void rotate(const Point& center, double angle) override;
  void reflect(const Point& center) override;
  void reflect(const Line& axis) override;
  void scale(const Point& center, double coefficient) override;
};

class Circle    :   public Ellipse    {
public:
  Circle(const Circle& other);
  Circle(const Point& center, double radius);

  double radius() const;
  double perimeter() const override;
  double area() const override;
};

class Rectangle :   public Polygon    {
public:
  Rectangle(const Rectangle& other);
  Rectangle(const Point& ll, const Point& ru, double sides_ratio);

  Point center() const;
  std::pair<Line, Line> diagonals() const;
  double perimeter() const override;
  double area() const override;
};

class Square    :   public Rectangle  {
public:
  Square(const Point& ll, const Point& ru);

  Circle circumscribedCircle();
  Circle inscribedCircle();
  double perimeter() const override;
  double area() const override;
};

class Triangle  :   public Polygon    {
public:
  Triangle(const Point& p1, const Point& p2, const Point& p3);

  Circle circumscribedCircle();
  Circle inscribedCircle();
  Point centroid();
  Point orthocenter();
  Line EulerLine();
  Circle ninePointsCircle();
  double perimeter() const override;
  double area() const override;
  bool containsPoint(const Point& p) const override;
};

struct Tools {
  static constexpr inline double PI = 3.141'592'653'589'793;
  static constexpr inline double EPS = 1e-8;
  static double Distance(const Point& p1, const Point& p2);
  static Point IntersectionLines(const Line& l1, const Line& l2);
  static Line GetPerpendicular(const Point& p, const Line& l);
  static std::pair<Point, Point> IntersectionCircles
    (const Point& c1, double rad1, const Point& c2, double rad2);
  static void RotatePoint(Point& p, const Point& center, double angle);
  static void ReflectPoint(Point& p, const Point& center);
  static void ReflectPoint(Point& p, const Line& axis);
  static void ScalePoint(Point& p, const Point& center, double coef);
};

// Tools
double Tools::Distance(const Point& p1, const Point& p2) {
  return sqrt((p1.x - p2.x) * (p1.x - p2.x) +
              (p1.y - p2.y) * (p1.y - p2.y));
};

Point Tools::IntersectionLines(const Line& l1, const Line& l2) {
  double determin = l1.a * l2.b - l2.a * l1.b;
  double x = (l1.b * l2.c - l2.b * l1.c) / determin;
  double y = (l2.a * l1.c - l1.a * l2.c) / determin;
  return Point(x, y);
}

Line Tools::GetPerpendicular(const Point& p, const Line& l) {
  double a = l.a;
  double b = l.b;
  if (fabs(a) < Tools::EPS) {
    return Line(1.0, 0.0, -p.x);
  }
  if (fabs(b) < Tools::EPS) {
    return Line(0.0, 1.0, -p.y);
  }
  double perp_a = -b;
  double perp_b = a;
  double perp_c = -(perp_a * p.x + perp_b * p.y);
  return Line(perp_a, perp_b, perp_c);
}

std::pair<Point, Point> Tools::IntersectionCircles
(const Point& c1, double rad1, const Point& c2, double rad2) {
  double delta_x = c2.x - c1.x;
  double delta_y = c2.y - c1.y;
  double d = Tools::Distance(c1, c2);
  
  double a = (rad1 * rad1 - rad2 * rad2 + d * d) / (2.0 * d);
  double h = sqrt(rad1 * rad1 - a * a);

  Point ptemp = {c1.x + a * delta_x / d, c1.y + a * delta_y / d};
  Point p1 = {ptemp.x + h * delta_y / d, ptemp.y - h * delta_x / d};
  Point p2 = {ptemp.x - h * delta_y / d, ptemp.y + h * delta_x / d};
  return {p1, p2};
}

void Tools::RotatePoint(Point& p, const Point& center, double angle) {
  angle = (angle / 180.0 * Tools::PI);
  double cos_theta = std::cos(angle);
  double sin_theta = std::sin(angle);
  double delta_x = p.x - center.x;
  double delta_y = p.y - center.y;
  p.x = (center.x + delta_x * cos_theta - delta_y * sin_theta);
  p.y = (center.y + delta_x * sin_theta + delta_y * cos_theta);
}

void Tools::ReflectPoint(Point& p, const Point& center) {
  p.x = 2.0 * center.x - p.x;
  p.y = 2.0 * center.y - p.y;
}

void Tools::ReflectPoint(Point& p, const Line& axis) {
  double a_ax = axis.a;
  double b_ax = axis.b;
  double c_ax = axis.c;
  double d = a_ax * a_ax + b_ax * b_ax;

  double x_proj = (b_ax * (b_ax * p.x - a_ax * p.y) - a_ax * c_ax) / d;
  double y_proj = (a_ax * (-b_ax * p.x + a_ax * p.y) - b_ax * c_ax) / d;

  p.x = 2.0 * x_proj - p.x;
  p.y = 2.0 * y_proj - p.y;
}

void Tools::ScalePoint(Point& p, const Point& center, double coef) {
  p.x = center.x + coef * (p.x - center.x);
  p.y = center.y + coef * (p.y - center.y);
}

// Point
Point::Point() :
  Point(0.0, 0.0)
{}

Point::Point(double x, double y) :
  x(x),
  y(y)
{}

bool operator==(const Point& p1, const Point& p2) {
  return (fabs(p1.x - p2.x) < Tools::EPS &&
          fabs(p1.y - p2.y) < Tools::EPS);
}

bool operator!=(const Point& p1, const Point& p2) {
  return !(p1 == p2);
}

// Line
Line::Line(const Line& other) :
  a(other.a),
  b(other.b),
  c(other.c)
{}

Line::Line(double a, double b, double c) :
  a(a),
  b(b),
  c(c)
{}

Line::Line(double k, double b) :
  Line::Line(k, -1.0, b)
{}

Line::Line(const Point& p1, const Point& p2) :
  a(p2.y - p1.y),
  b(p1.x - p2.x),
  c(-(a * p1.x + b * p1.y))
{}

Line::Line(const Point& p1, double k) :
  Line::Line(k, -1.0, p1.y - k * p1.x)
{}

bool operator==(const Line& first, const Line& second) {
  double a_ratio = first.a / second.a;
  double b_ratio = first.b / second.b;
  double c_ratio = first.c / second.c;
  if (fabs(a_ratio - b_ratio) < Tools::EPS &&
      fabs(b_ratio - c_ratio) < Tools::EPS &&
      fabs(c_ratio - a_ratio) < Tools::EPS) {
    return true;
  }
  return false;
}

bool operator!=(const Line& first, const Line& second) {
  return !(first == second);
}

// Polygon
Polygon::Polygon(const Polygon& other) :
  vertices(other.vertices)
{}

Polygon::Polygon(const std::vector<Point>& points) :
  vertices(points)
{}

template<typename... Points> Polygon::Polygon(const Points&... points) :
  vertices{points...}
{}

size_t Polygon::verticesCount() const {
  return vertices.size();
}

std::vector<Point> Polygon::getVertices() const {
  return vertices;
}

bool Polygon::isConvex() const {
  int n = vertices.size();
  bool has_positive = false;
  bool has_negative = false;
  for (int i = 0; i < n; ++i) {
    Point a = vertices[i];
    Point b = vertices[(i + 1) % n];
    Point c = vertices[(i + 2) % n];
    double cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross > Tools::EPS) {
      has_positive = true;
    }
    if (cross < -Tools::EPS) {
      has_negative = true;
    }
    if (has_positive && has_negative) {
      return false;
    }
  }
  return true;
}

void Polygon::rotate(const Point& center, double angle) {
  for (Point& v : vertices) {
    Tools::RotatePoint(v, center, angle);
  }
}

void Polygon::reflect(const Point& center) {
  for (Point& v : vertices) {
    Tools::ReflectPoint(v, center);
  }
}

void Polygon::reflect(const Line& axis) {
  for (Point& v : vertices) {
    Tools::ReflectPoint(v, axis);
  }
}

void Polygon::scale(const Point& center, double coefficient) {
  for (auto& v : vertices) {
    Tools::ScalePoint(v, center, coefficient);
  }
}

// Ellipse
Ellipse::Ellipse(const Ellipse& other) :
  focus1(other.focus1),
  focus2(other.focus2),
  dist(other.dist)
{}

Ellipse::Ellipse(const Point& f1, const Point& f2, double distance) :
  focus1(f1),
  focus2(f2),
  dist(distance)
{}

Ellipse::Ellipse(const Point& center, double radius) :
  Ellipse::Ellipse(center, center, radius * 2.0)
{}

std::pair<Point, Point> Ellipse::focuses() const {
  return {focus1, focus2};
}

std::pair<Line, Line> Ellipse::directrices() const {
  Point cntr = center();
  double e = eccentricity();
  double directrice_dis = dist / (e * 2.0);
  double theta = std::atan2(focus2.y - focus1.y, focus2.x - focus1.x);
  double normal_x = -std::sin(theta);
  double normal_y = std::cos(theta);
  Point directrix1 = {
    cntr.x + directrice_dis * std::cos(theta),
    cntr.y + directrice_dis * std::sin(theta)
  };
  Point directrix2 = {
    cntr.x - directrice_dis * std::cos(theta),
    cntr.y - directrice_dis * std::sin(theta)
  };
  double a1, a2, b1, b2, c1, c2;
  a1 = a2 = normal_x;
  b1 = b2 = normal_y;
  c1 = -(a1 * directrix1.x + b1 * directrix1.y);
  c2 = -(a2 * directrix2.x + b2 * directrix2.y);
  return {Line(a1, b1, c1), Line(a2, b2, c2)};
}

double Ellipse::eccentricity() const {
  return Tools::Distance(focus1, focus2) / dist;
}

Point Ellipse::center() const {
  return Point((focus1.x + focus2.x) / 2.0, (focus1.y + focus2.y) / 2.0);
}

void Ellipse::rotate(const Point& center, double angle) {
  Tools::RotatePoint(focus1, center, angle);
  Tools::RotatePoint(focus2, center, angle);
}

void Ellipse::reflect(const Point& center) {
  Tools::ReflectPoint(focus1, center);
  Tools::ReflectPoint(focus2, center);
}

void Ellipse::reflect(const Line& axis) {
  Tools::ReflectPoint(focus1, axis);
  Tools::ReflectPoint(focus2, axis);
}

void Ellipse::scale(const Point& center, double coefficient) {
  Tools::ScalePoint(focus1, center, coefficient);
  Tools::ScalePoint(focus2, center, coefficient);
  dist *= coefficient;
}

// Circle
Circle::Circle(const Circle& other) :
  Ellipse(other)
{}

Circle::Circle(const Point& center, double radius) :
  Ellipse(center, radius)
{}

double Circle::radius() const {
  return (dist / 2.0);
}

// Rectangle
Rectangle::Rectangle(const Rectangle& other) :
  Polygon(other.vertices)
{}

Rectangle::Rectangle(const Point& p1, const Point& p2, double ratio) {
  ratio = (ratio < 1.0 ? 1.0 / ratio : ratio);
  double diag_len = Tools::Distance(p1, p2);
  double small_side = sqrt(diag_len * diag_len / (ratio * ratio + 1.0));
  double large_side = ratio * small_side;

  std::pair<Point, Point> intersections =
  Tools::IntersectionCircles(p1, small_side, p2, large_side);

  Point p3 = intersections.first;
  if ((p2.x - p1.x) * (p3.y - p1.y) - (p2.y - p1.y) * (p3.x - p1.x) <= 0) {
    p3 = intersections.second;
  }
  Point p4(p1.x + p2.x - p3.x, p1.y + p2.y - p3.y);
  vertices = {p1, p3, p2, p4};
}

Point Rectangle::center() const {
  double average_x = (vertices[0].x + vertices[1].x + vertices[2].x + vertices[3].x);
  double average_y = (vertices[0].y + vertices[1].y + vertices[2].y + vertices[3].y);
  return Point(average_x / 4.0, average_y / 4.0);
}

std::pair<Line, Line> Rectangle::diagonals() const {
  return {Line(vertices[0], vertices[2]), Line(vertices[1], vertices[3])};
}

// Square
Square::Square(const Point& left_lower, const Point& right_upper) :
  Rectangle(left_lower, right_upper, 1.0)
{}

Circle Square::circumscribedCircle() {
  Point circle_center = Rectangle::center();
  circle_center.x = (vertices[0].x + vertices[2].x) / 2.0;
  circle_center.y = (vertices[0].y + vertices[2].y) / 2.0; // Радиус - половина диагонали
  return Circle(circle_center, Tools::Distance(vertices[0], vertices[2]) / 2.0);
}

Circle Square::inscribedCircle() {
  Point circle_center = Rectangle::center();
  circle_center.x = (vertices[0].x + vertices[2].x) / 2.0;
  circle_center.y = (vertices[0].y + vertices[2].y) / 2.0; // Радиус - половина стороны
  return Circle(circle_center, Tools::Distance(vertices[0], vertices[1]) / 2.0);
}

// Triagnle
Triangle::Triangle(const Point& p1, const Point& p2, const Point& p3) :
  Polygon(p1, p2, p3)
{};
Circle Triangle::circumscribedCircle() {
  Point& A = vertices[0];
  Point& B = vertices[1];
  Point& C = vertices[2];
  double D = 2.0 * (A.x * (B.y - C.y) +
                    B.x * (C.y - A.y) +
                    C.x * (A.y - B.y));
  double Ux = ((A.x * A.x + A.y * A.y) * (B.y - C.y) +
               (B.x * B.x + B.y * B.y) * (C.y - A.y) +
               (C.x * C.x + C.y * C.y) * (A.y - B.y)) / D;
  double Uy = ((A.x * A.x + A.y * A.y) * (C.x - B.x) +
               (B.x * B.x + B.y * B.y) * (A.x - C.x) +
               (C.x * C.x + C.y * C.y) * (B.x - A.x)) / D;
  Point center(Ux, Uy);
  return Circle(center, Tools::Distance(center, A));
}

Circle Triangle::inscribedCircle() {
  double length_opp0 = Tools::Distance(vertices[1], vertices[2]);
  double length_opp1 = Tools::Distance(vertices[0], vertices[2]);
  double length_opp2 = Tools::Distance(vertices[0], vertices[1]);
  double x_numer = vertices[0].x * length_opp0 +
                   vertices[1].x * length_opp1 +
                   vertices[2].x * length_opp2;
  double y_numer = vertices[0].y * length_opp0 +
                   vertices[1].y * length_opp1 +
                   vertices[2].y * length_opp2;
  Point center(x_numer / perimeter(), y_numer / perimeter());
  return Circle(center, area() / (perimeter() / 2));
}

Point Triangle::centroid() {
  double x_med = (vertices[0].x + vertices[1].x + vertices[2].x) / 3;
  double y_med = (vertices[0].y + vertices[1].y + vertices[2].y) / 3;
  return Point(x_med, y_med);
}

Point Triangle::orthocenter() {
  Line side_01 = Line(vertices[0], vertices[1]);
  Line side_12 = Line(vertices[1], vertices[2]);
  Line height_from_ver2 = Tools::GetPerpendicular(vertices[2], side_01);
  Line height_from_ver0 = Tools::GetPerpendicular(vertices[0], side_12);
  return Tools::IntersectionLines(height_from_ver2, height_from_ver0);
}

Line Triangle::EulerLine() {
  return Line(centroid(), orthocenter());
}

Circle Triangle::ninePointsCircle() {
  Circle circum = circumscribedCircle();
  Point ortho = orthocenter();
  Point center((ortho.x + circum.center().x) / 2.0,
               (ortho.y + circum.center().y) / 2.0);
  return Circle(center, circum.radius() / 2.0);
}

// Shape method overrides
double Polygon::perimeter()   const {
  double per = 0.0;
  for (size_t i = 0; i < vertices.size() - 1; ++i) {
    per += Tools::Distance(vertices[i], vertices[i + 1]);
  }
  return per;
}

double Ellipse::perimeter()   const {
  double a = dist / 2.0; 
  double c = Tools::Distance(focus1, focus2) / 2.0;
  double b = std::sqrt(a * a - c * c);
  return Tools::PI * (3 * (a + b) - sqrt((3 * a + b) * (a + 3 * b)));
}

double Circle::perimeter()    const {
  return 2.0 * Tools::PI * radius();
}

double Rectangle::perimeter() const {
  return Polygon::perimeter();
}

double Square::perimeter()    const {
  return 4 * Tools::Distance(vertices[0], vertices[1]);
}

double Triangle::perimeter()  const {
  return (Tools::Distance(vertices[1], vertices[2]) + 
          Tools::Distance(vertices[0], vertices[2]) + 
          Tools::Distance(vertices[0], vertices[1]));
}

double Polygon::area()    const {
  size_t n = vertices.size();
  double result = 0;
  for (int i = 0; i < int(n); ++i) {
    result += vertices[i].x * vertices[(i + 1) % n].y;
    result -= vertices[i].y * vertices[(i + 1) % n].x;
  }
  return fabs(result) / 2.0;
}

double Ellipse::area()    const {
  double a = dist / 2.0; 
  double c = Tools::Distance(focus1, focus2) / 2.0;
  double b = std::sqrt(a * a - c * c);
  return Tools::PI * a * b;  
}

double Circle::area()     const {
  return Ellipse::area();
}

double Rectangle::area()  const {
  return Tools::Distance(vertices[0], vertices[1]) *
         Tools::Distance(vertices[1], vertices[2]);
}

double Square::area()     const {
  return Rectangle::area();
}

double Triangle::area()   const {
  double length_opp0 = Tools::Distance(vertices[1], vertices[2]);
  double length_opp1 = Tools::Distance(vertices[0], vertices[2]);
  double length_opp2 = Tools::Distance(vertices[0], vertices[1]);
  double half_per = perimeter() / 2.0;
  double result = half_per * (half_per - length_opp0) * (half_per - length_opp1) * (half_per - length_opp2);
  return sqrt(result);
}

bool Shape::operator==(const Shape& other)    const {
  const Polygon* other_as_polygon = dynamic_cast<const Polygon*>(&other);
  const Polygon* this_as_polygon = dynamic_cast<const Polygon*>(this);
  if (this_as_polygon != nullptr && other_as_polygon != nullptr) {
    const auto& this_ver = this_as_polygon->vertices;
    const auto& other_ver = other_as_polygon->vertices;
    if (this_ver.size() != other_ver.size()) {
      return false;
    }
    size_t n = this_ver.size();
    for (size_t shift = 0; shift < n; ++shift) {
      bool match = true;
      bool reverse_match = true;
      for (size_t i = 0; i < n; ++i) {
        if (this_ver[i] != other_ver[(i + shift) % n]) {
          match = false;
        }
        if (this_ver[i] != other_ver[(n + shift - i) % n]) {
          reverse_match = false;
        }
        if (!match && !reverse_match) {
          break;
        }
      }
      if (match || reverse_match) {
        return true;
      }
    }
    return false;
  }
  const Ellipse* other_as_ellipse = dynamic_cast<const Ellipse*>(&other);
  const Ellipse* this_as_ellipse = dynamic_cast<const Ellipse*>(this);
  if (other_as_ellipse != nullptr && this_as_ellipse != nullptr) {
    Ellipse this_ = *this_as_ellipse;
    Ellipse other_ = *other_as_ellipse;
    if (this_.dist != other_.dist) {
      return false;
    }
    if ((this_.focus1 == other_.focus1 && this_.focus2 == other_.focus2) ||
        (this_.focus1 == other_.focus2 && this_.focus2 == other_.focus1)) {
      return true;
    }
    return false;
  }
  return false;
}

bool Shape::isCongruentTo(const Shape& other) const {
  const Polygon* other_as_polygon = dynamic_cast<const Polygon*>(&other);
  const Polygon* this_as_polygon = dynamic_cast<const Polygon*>(this);
  if (this_as_polygon != nullptr && other_as_polygon != nullptr) {
    Polygon this_ = *this_as_polygon;
    Polygon other_ = *other_as_polygon;
    if (this_.verticesCount() != other_.verticesCount()) {
      return false;
    }
    auto ComputeSidesAndAngles = [](const Polygon& poly) {
      size_t n = poly.verticesCount();
      std::vector<double> sides;
      std::vector<double> angles;
      for (size_t i = 0; i < n; ++i) {
        sides.push_back(Tools::Distance(poly.vertices[i], poly.vertices[(i + 1) % n]));
        Point a = poly.vertices[i];
        Point b = poly.vertices[(i + 1) % n];
        Point c = poly.vertices[(i + 2) % n];
        double angle_cos = ((b.x - a.x) * (c.x - b.x) + (b.y - a.y) * (c.y - b.y)) /
                            (Tools::Distance(a, b) * Tools::Distance(b, c));
        angles.push_back(std::acos(std::max(-1.0, std::min(1.0, angle_cos))));
      }
      return std::make_pair(sides, angles);
    };
    auto [sides1, angles1] = ComputeSidesAndAngles(this_);
    auto [sides2, angles2] = ComputeSidesAndAngles(other_);

    auto IsCyclicMatch = [](const std::vector<double>& a, const std::vector<double>& b) {
      size_t n = a.size();
      for (size_t shift = 0; shift < n; ++shift) {
        bool match = true;
        bool mirror_match = true;
        for (size_t i = 0; i < n; ++i) {
          if (std::fabs(a[i] - b[(i + shift) % n]) > Tools::EPS) match = false;
          if (std::fabs(a[i] - b[(n + shift - i) % n]) > Tools::EPS) mirror_match = false;
          if (!match && !mirror_match) break;
        }
        if (match || mirror_match) {
          return true;
        }
      }
      return false;
    };
    return (IsCyclicMatch(sides1, sides2) && IsCyclicMatch(angles1, angles2));
  }
  const Ellipse* other_as_ellipse = dynamic_cast<const Ellipse*>(&other);
  const Ellipse* this_as_ellipse = dynamic_cast<const Ellipse*>(this);
  if (this_as_ellipse != nullptr && other_as_ellipse != nullptr) {
    Ellipse this_ = *this_as_ellipse;
    Ellipse other_ = *other_as_ellipse;
    if (this_.dist != other_.dist) {
      return false;
    }
    if (Tools::Distance(this_.focus1, this_.focus2) == Tools::Distance(other_.focus1, other_.focus2)) {
      return true;
    }
    return false;
  }
  return false;
}

bool Shape::isSimilarTo(const Shape& other)   const {
  const Polygon* other_as_polygon = dynamic_cast<const Polygon*>(&other);
  const Polygon* this_as_polygon = dynamic_cast<const Polygon*>(this);
  if (this_as_polygon != nullptr && other_as_polygon != nullptr) {
    Polygon this_ = *this_as_polygon;
    Polygon other_ = *other_as_polygon;
    if (this_.verticesCount() != other_.verticesCount()) {
      return false;
    }
    auto computeSidesAndAngles = [](const Polygon& poly) {
      size_t n = poly.verticesCount();
      std::vector<double> sides, angles;
      for (size_t i = 0; i < n; ++i) {
        sides.push_back(Tools::Distance(poly.vertices[i], poly.vertices[(i + 1) % n]));
        Point a = poly.vertices[i];
        Point b = poly.vertices[(i + 1) % n];
        Point c = poly.vertices[(i + 2) % n];
        double angle_cos = ((b.x - a.x) * (c.x - b.x) + (b.y - a.y) * (c.y - b.y)) /
                            (Tools::Distance(a, b) * Tools::Distance(b, c));
        angles.push_back(std::acos(std::max(-1.0, std::min(1.0, angle_cos))));
      }
      return std::make_pair(sides, angles);
    };
    auto [sides1, angles1] = computeSidesAndAngles(this_);
    auto [sides2, angles2] = computeSidesAndAngles(other_);
    auto isAngleMatch = [](const std::vector<double>& a, const std::vector<double>& b) {
      size_t n = a.size();
      for (size_t shift = 0; shift < n; ++shift) {
        bool match = true, mirrorMatch = true;
        for (size_t i = 0; i < n; ++i) {
          if (std::fabs(a[i] - b[(i + shift) % n]) > Tools::EPS) match = false;
          if (std::fabs(a[i] - b[(n + shift - i) % n]) > Tools::EPS) mirrorMatch = false;
          if (!match && !mirrorMatch) {
            break;
          }
        }
        if (match || mirrorMatch) {
          return true;
        }
      }
      return false;
    };
    if (!isAngleMatch(angles1, angles2)) {
      return false;
    }
    auto isProportionalMatch = [](const std::vector<double>& a, const std::vector<double>& b) {
      size_t n = a.size();
      for (size_t shift = 0; shift < n; ++shift) {
        bool match = true, mirrorMatch = true;
        double ratio = a[0] / b[shift];
        for (size_t i = 0; i < n; ++i) {
          if (std::fabs(a[i] / b[(i + shift) % n] - ratio) > Tools::EPS) match = false;
          if (std::fabs(a[i] / b[(n + shift - i) % n] - ratio) > Tools::EPS) mirrorMatch = false;
          if (!match && !mirrorMatch) {
            break;
          }
        }
        if (match || mirrorMatch) {
          return true;
        }
      }
      return false;
    };
    return isProportionalMatch(sides1, sides2);
  }
  const Ellipse* other_as_ellipse = dynamic_cast<const Ellipse*>(&other);
  const Ellipse* this_as_ellipse = dynamic_cast<const Ellipse*>(this);
  if (this_as_ellipse != nullptr && other_as_ellipse != nullptr) {
    Ellipse this_ = *this_as_ellipse;
    Ellipse other_ = *other_as_ellipse;
    return (this_.eccentricity() == other_.eccentricity());
  }
  return false;
}

bool Polygon::containsPoint(const Point& p)   const {
  size_t len = verticesCount();
  bool res = false;
  for (size_t i = 0, j = len - 1; i < len; j = i++) {
    const Point& pi = vertices[i];
    const Point& pj = vertices[j];
    if (((pi.y > p.y) != (pj.y > p.y)) &&
      (p.x < (pj.x - pi.x) * (p.y - pi.y) / (pj.y - pi.y) + pi.x)) {
      res = !res;
    }
  }
  return res;
}

bool Ellipse::containsPoint(const Point& p)   const {
  double dist1 = Tools::Distance(p, focus1);
  double dist2 = Tools::Distance(p, focus2);
  return (dist1 + dist2 <= dist + Tools::EPS);
}

bool Triangle::containsPoint(const Point& p)  const {
  double total_area = area();
  double area1 = Triangle(vertices[0], vertices[1], p).area();
  double area2 = Triangle(vertices[1], vertices[2], p).area();
  double area3 = Triangle(vertices[2], vertices[0], p).area();
  return fabs(total_area - (area1 + area2 + area3)) < Tools::EPS;
}
