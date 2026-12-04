#include <iostream>
using namespace std;
class Point {
private:
    int x, y;
public:
    Point(int x = 0, int y = 0) : x(x), y(y) {}
    Point& operator++() {
        ++x; ++y;
        return *this;
    }
    Point operator++(int) {
        Point old = *this;
        ++x; ++y;
        return old;
    }
    Point& operator--() {
        --x; --y;
        return *this;
    }
    Point operator--(int) {
        Point old = *this;
        --x; --y;
        return old;
    }
    friend ostream& operator<<(ostream& os, const Point& p) {
        return os << "(" << p.x << ", " << p.y << ")" << endl;
    }
};
int main() {
    Point p(3, 4);
    cout << p << ++p << p++ << --p << p-- << p;
    return 0;
}