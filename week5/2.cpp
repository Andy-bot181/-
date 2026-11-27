#include <iostream>
#include<iomanip>
using namespace std;
class BaseClass {
private:
	int a, b;
public:
	BaseClass(){}
	BaseClass(int a,int b):a(a),b(b){}
	int fn1()const { return a + b; }
	int fn2()const { return a - b; }
};
class DerivedClass :public BaseClass{
private:
	int c, d;
public:
	DerivedClass(int a,int b):BaseClass(a,b),c(a),d(b){}
	int fn1()const { return c * d;  }
	int fn2()const { return c / d;  }
};
int main() {
	int a, b;
	cin >> a >> b;
	DerivedClass first(a, b);
	cout << first.BaseClass::fn1() <<" " << first.BaseClass::fn2() <<" " << first.fn1()<<" "<< first.fn2() << endl;
	BaseClass* second = &first;
	cout << second->BaseClass::fn1() << " " << second->BaseClass::fn2() << " " << second->fn1() << " " << second->fn2() << endl;
	DerivedClass* third = &first;
	cout << third->BaseClass::fn1() << " " << third->BaseClass::fn2() << " " << third->fn1() << " " << third->fn2() << endl;
	return 0;
}
