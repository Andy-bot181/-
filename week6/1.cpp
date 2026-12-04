#include<iomanip>
#include<iostream>
using namespace std;
class Shape {
public:
	virtual double getArea() const=0;
	virtual double getPrim() const=0;
};
class Circle:public Shape {
private:
	double r;
public:
	Circle(double r):r(r){}
	const double PI = 3.1415926;
	double getArea()const override {
		return PI * r * r;
	}
	double getPrim()const override {
		return 2 * PI * r;
	}
};
class Rectangle:public Shape {
private:
	double a, b;
public:
	Rectangle(double a,double b):a(a),b(b){}
	double getArea()const override {
		return a*b;
	}
	double getPrim()const override {
		return a+a+b+b;
	}
};
int main() {
	double r, a, b;
	cin >> r >> a >> b;
	Shape* s[2];
	s[0] = new Circle(r);
	s[1] = new Rectangle(a, b);
	for (int i = 0;i < 2;i++) {
		cout <<fixed<<setprecision(2)<< s[i]->getArea() <<" " << s[i]->getPrim() << endl;
		delete s[i];
	}
	return 0;
}