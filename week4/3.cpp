#include<iostream>
#include<string>
using namespace std;
int main() {
	string s1;
	getline(cin, s1);
	int count = 0;
	for (int i = 0;i < s1.size();i++) {
		if (s1[i] != ' ')count++;
	}
	cout << count;
	return 0;
}