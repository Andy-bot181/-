#include<iostream>
using namespace std;
class Cat {
private:
	static int numOfCats;
public:
	static void getnumOfCats(int i);
};
void Cat::getnumOfCats(int i) {
	cout << "the number of cat is " << i << endl;
}
int Cat::numOfCats = 0;
int main() {
	int i;
	cin >> i;
	Cat c1;
	c1.getnumOfCats(i);
	return 0;
}