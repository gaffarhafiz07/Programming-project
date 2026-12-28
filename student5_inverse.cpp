// student5_inverse.cpp - written by Student 5
// Complete file: compile it alone.
#include <iostream>
#include <string>
#include <cstdlib>
#include <cctype>
#include <cmath>
#include <sstream>
#include <iomanip>
using namespace std;

// ==================== SUPPORT CODE (needed to compile) ====================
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

// Removes spaces from the start and end of a line
string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Reads an unsigned decimal number starting at pos. Returns false if there is none.
bool readNumber(const string& s, size_t& pos, float& value) {
    size_t start = pos;
    int digits = 0;
    while (pos < s.size() && isdigit((unsigned char)s[pos])) { pos++; digits++; }
    if (pos < s.size() && s[pos] == '.') {
        pos++;
        while (pos < s.size() && isdigit((unsigned char)s[pos])) { pos++; digits++; }
    }
    if (digits == 0) { pos = start; return false; }
    if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
        size_t p = pos + 1;
        if (p < s.size() && (s[p] == '+' || s[p] == '-')) p++;
        if (p < s.size() && isdigit((unsigned char)s[p])) {
            while (p < s.size() && isdigit((unsigned char)s[p])) p++;
            pos = p;
        }
    }
    value = atof(s.substr(start, pos - start).c_str());
    return true;
}

// Reads one matrix element, for example: 5, -2.5, 3i, -i, 3+4i
// The idea is to read it term by term: at most one real and one imaginary
bool parseComplex(const string& s, Complex& out) {
    float re = 0, im = 0;
    bool hasReal = false, hasImag = false;
    size_t pos = 0;
    while (pos < s.size()) {
        float sign = 1;
        if (s[pos] == '+' || s[pos] == '-') {
            if (s[pos] == '-') sign = -1;
            pos++;
        } else if (pos != 0) {
            return false;
        }
        float v = 1;   // stays 1 if we only find "i"
        bool hasNumber = readNumber(s, pos, v);
        if (pos < s.size() && (s[pos] == 'i' || s[pos] == 'j')) {
            if (hasImag) return false;
            im = sign * v;
            hasImag = true;
            pos++;
        } else {
            if (!hasNumber || hasReal || hasImag) return false;
            re = sign * v;
            hasReal = true;
        }
    }
    if (!hasReal && !hasImag) return false;
    out = Complex(re, im);
    return true;
}

// Prints 4 decimals, then removes the zeros we do not need
string formatNumber(float v) {
    ostringstream ss;
    ss << fixed << setprecision(4) << v;
    string s = ss.str();
    if (s.find('.') != string::npos) {
        while (s[s.size() - 1] == '0') s.erase(s.size() - 1);
        if (s[s.size() - 1] == '.') s.erase(s.size() - 1);
    }
    if (s == "-0") s = "0";
    return s;
}

string formatComplex(const Complex& c) {
    string re = formatNumber(c.real());
    string im = formatNumber(c.imag());
    if (im == "0") return re;
    // write "i" instead of "1i"
    string imagPart;
    if (im == "1")
        imagPart = "i";
    else if (im == "-1")
        imagPart = "-i";
    else
        imagPart = im + "i";

    if (re == "0") return imagPart;
    if (imagPart[0] == '-') return re + imagPart;
    return re + "+" + imagPart;
}

const int MAX_SIZE = 100;

class Matrix {
private:
    Complex data[MAX_SIZE][MAX_SIZE];
    int rows, cols;
    void swapRows(int a, int b) {
        for (int j = 0; j < cols; j++) {
            Complex t = data[a][j];
            data[a][j] = data[b][j];
            data[b][j] = t;
        }
    }
    // row with the largest value in this column (at or below the diagonal)
    int findPivot(int col) const {
        int best = col;
        for (int i = col + 1; i < rows; i++)
            if (data[i][col].magnitude() > data[best][col].magnitude()) best = i;
        return best;
    }
    float columnMax(int col) const {
        float m = 0;
        for (int i = 0; i < rows; i++)
            if (data[i][col].magnitude() > m) m = data[i][col].magnitude();
        return m;
    }
    void setIdentity(int n) {
        rows = cols = n;
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                data[i][j] = Complex(i == j ? 1 : 0);
    }

public:
    Matrix() : rows(0), cols(0) {}

    string toString() const {
        string s = "[";
        for (int i = 0; i < rows; i++) {
            if (i > 0) s += ";";
            for (int j = 0; j < cols; j++) {
                if (j > 0) s += " ";
                s += formatComplex(data[i][j]);
            }
        }
        return s + "]";
    }

    bool parse(const string& line);
    bool inverse(Matrix& result) const;   // MY PART, written below
};

// Reads text like [1 2;3 4]. Rows are split by ; and numbers by spaces
bool Matrix::parse(const string& line) {
    string s = trim(line);
    if (s.size() < 3 || s[0] != '[' || s[s.size() - 1] != ']') return false;
    s = s.substr(1, s.size() - 2);
    rows = cols = 0;
    size_t start = 0;
    while (true) {
        size_t end = s.find(';', start);
        string rowText = (end == string::npos) ? s.substr(start) : s.substr(start, end - start);
        if (rows >= MAX_SIZE) return false;
        istringstream in(rowText);
        string token;
        int n = 0;
        while (in >> token) {
            if (n >= MAX_SIZE || !parseComplex(token, data[rows][n])) return false;
            n++;
        }
        if (n == 0 || (rows > 0 && n != cols)) return false;
        cols = n;
        rows++;
        if (end == string::npos) break;
        start = end + 1;
    }
    return true;
}

// ==================== MY PART: inverse ====================
// Gauss-Jordan: whatever we do to the copy, we also do to the identity.
// Fails if the matrix is not square or has no inverse.
bool Matrix::inverse(Matrix& result) const {
    if (rows != cols) return false;
    static Matrix a;
    a = *this;
    result.setIdentity(rows);
    for (int c = 0; c < rows; c++) {
        int p = a.findPivot(c);
        // a tiny pivot means the matrix is singular (float rounding)
        if (a.data[p][c].magnitude() <= 1e-6f * columnMax(c)) return false;
        a.swapRows(p, c);
        result.swapRows(p, c);
        Complex pivot = a.data[c][c];
        for (int j = 0; j < cols; j++) {
            a.data[c][j] = a.data[c][j].divide(pivot);
            result.data[c][j] = result.data[c][j].divide(pivot);
        }
        for (int i = 0; i < rows; i++) {
            if (i == c) continue;
            Complex f = a.data[i][c];
            for (int j = 0; j < cols; j++) {
                a.data[i][j] = a.data[i][j].subtract(f.multiply(a.data[c][j]));
                result.data[i][j] = result.data[i][j].subtract(f.multiply(result.data[c][j]));
            }
        }
    }
    return true;
}

// ==================== MY TEST ====================
int main() {
    static Matrix m, r;
    m.parse("[1 -2.5;4 5.2]");
    m.inverse(r);
    cout << "Expected: [0.3421 0.1645;-0.2632 0.0658]" << endl;
    cout << "Actual:   " << r.toString() << endl;
    if (r.toString() == "[0.3421 0.1645;-0.2632 0.0658]") cout << "PASS" << endl;
    else cout << "FAIL" << endl;
    return 0;
}
