#include<iostream>
using namespace std;
const double PI=3.1415926;
class SimpleCircle {
private:
	int* itsRadius;
public:
	SimpleCircle(int *a):itsRadius(a){}
	double perimeter() {
		return 2 * PI * (*itsRadius);
	}
	double square() {
		return PI * (*itsRadius) * (*itsRadius);
	}
};
int main() {
	int m;
	cin >> m;
	SimpleCircle a(&m);
	cout << a.perimeter() << " " << a.square();
	return 0;
}