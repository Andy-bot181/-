#include<iostream>
#include<string>
using namespace std;
void reverse(string s) {
	for (int i = 0 ,j = (int)s.size()-1;i < j;i++, j--) {
		swap(s[i], s[j]);
	}
	cout << s;
}
int main() {
	string s;
	getline(cin, s);
	reverse(s);
	
	return 0;
}