// student1_complex.cpp - written by Student 1
// Complete file: compile it alone.
#include <iostream>
#include <cmath>
using namespace std;

// ==================== MY PART: class Complex ====================
// A single complex number
class Complex {
private:
    float re, im;
public:
    Complex(float r = 0, float i = 0) : re(r), im(i) {}
    float real() const { return re; }
    float imag() const { return im; }
    float magnitude() const { return hypot(re, im); }
    Complex add(const Complex& o) const { return Complex(re + o.re, im + o.im); }
    Complex subtract(const Complex& o) const { return Complex(re - o.re, im - o.im); }
    Complex multiply(const Complex& o) const {
        return Complex(re * o.re - im * o.im, re * o.im + im * o.re);
    }
    Complex divide(const Complex& o) const {   // o must not be zero
        float d = o.re * o.re + o.im * o.im;
        return Complex((re * o.re + im * o.im) / d, (im * o.re - re * o.im) / d);
    }
};

// ==================== MY TEST ====================
int main() {
    Complex a(1, 2), b(3, -1);
    Complex s = a.add(b);
    cout << "Expected: 4 1" << endl;
    cout << "Actual:   " << s.real() << " " << s.imag() << endl;
    if (s.real() == 4 && s.imag() == 1) cout << "PASS" << endl;
    else cout << "FAIL" << endl;
    return 0;
}
