#include<iostream>
using namespace std;
class X;
class Y;
class Z;
void h(X* x);
class Y {
public:
    Y() {}
    void g(X* x);
};
    class Z {
    public:
        Z() {}
        void f(X* x);
    };
class X {
private:
    int i;
    friend void Y::g(X* x);
    friend Z;
    friend void h(X* x);
public:
    X(int j) : i(j) {}
    void show() { cout << i << endl; }   
};
void Y::g(X* x) { x->i += 1; }
void Z::f(X* x) { x->i += 5; }
void h(X* x) { x->i += 10; }
int main() {
    int j;
    cin >> j;
    X a1(j);
    Y a2;
    Z a3;

    a1.show();
    h(&a1);
    a1.show();
    a2.g(&a1);
    a1.show();
    a3.f(&a1);
    a1.show();
    return 0;
}