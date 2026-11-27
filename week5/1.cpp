#include <iostream>
#include<iomanip>
using namespace std;
class Shape {
public:
	Shape(){}
};
class Circle:public Shape{
private:
	double radius;
	double PI = 3.1415926535897;
public:
	Circle(double r):radius(r){}
	double getArea()const { return PI * radius * radius; }
};
class Rectangle :public Shape {
private:
	int l, w;
public:
	Rectangle(){}
	Rectangle(int l,int w):l(l),w(w){}
	int getArea()const { return l * w; }
};
class Square :public Rectangle {
public:
	Square(int a):Rectangle(a,a){}
};
int main() {
	double radius;
	int l, w, a;
	cin >> radius >> l >> w >> a;
	Circle yuan(radius);
	Rectangle chang(l, w);
	Square zheng(a);
	cout<<fixed<<setprecision(2) << yuan.getArea() << endl;
	cout << chang.getArea() << endl;
	cout << zheng.getArea() << endl;
	return 0;
}