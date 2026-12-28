// Matrix calculator project (CSE231s)
// Every element is stored as a complex number, so real matrices are just
// the case where the imaginary part is zero.
#include <iostream>
#include <string>
#include <cstdlib>
#include <cctype>
#include <cmath>
#include <sstream>
#include <iomanip>
using namespace std;

const int MAX_SIZE = 100;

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

// The matrix itself. The arrays are big (100x100), so temporary matrices
// are declared static, otherwise the stack can overflow.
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

    // Reads text like [1 2;3 4]. Rows are split by ; and numbers by spaces
    bool parse(const string& line) {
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

    bool add(const Matrix& o, Matrix& result) const {
        if (rows != o.rows || cols != o.cols) return false;
        result.rows = rows; result.cols = cols;
        for (int i = 0; i < rows; i++)
            for (int j = 0; j < cols; j++)
                result.data[i][j] = data[i][j].add(o.data[i][j]);
        return true;
    }

    bool subtract(const Matrix& o, Matrix& result) const {
        if (rows != o.rows || cols != o.cols) return false;
        result.rows = rows; result.cols = cols;
        for (int i = 0; i < rows; i++)
            for (int j = 0; j < cols; j++)
                result.data[i][j] = data[i][j].subtract(o.data[i][j]);
        return true;
    }

    // result must be a different object from both operands
    bool multiply(const Matrix& o, Matrix& result) const {
        if (cols != o.rows) return false;
        result.rows = rows; result.cols = o.cols;
        for (int i = 0; i < rows; i++)
            for (int j = 0; j < o.cols; j++) {
                Complex sum;
                for (int k = 0; k < cols; k++)
                    sum = sum.add(data[i][k].multiply(o.data[k][j]));
                result.data[i][j] = sum;
            }
        return true;
    }

    void transpose(Matrix& result) const {
        result.rows = cols; result.cols = rows;
        for (int i = 0; i < rows; i++)
            for (int j = 0; j < cols; j++)
                result.data[j][i] = data[i][j];
    }

    // Make the matrix upper triangular, then multiply the diagonal.
    // Each row swap changes the sign.
    bool determinant(Complex& det) const {
        if (rows != cols) return false;
        static Matrix a;
        a = *this;
        det = Complex(1);
        for (int c = 0; c < rows; c++) {
            int p = a.findPivot(c);
            if (a.data[p][c].magnitude() <= 1e-6f * columnMax(c)) { det = Complex(0); return true; }
            if (p != c) { a.swapRows(p, c); det = det.multiply(Complex(-1)); }
            det = det.multiply(a.data[c][c]);
            for (int i = c + 1; i < rows; i++) {
                Complex f = a.data[i][c].divide(a.data[c][c]);
                for (int j = c; j < cols; j++)
                    a.data[i][j] = a.data[i][j].subtract(f.multiply(a.data[c][j]));
            }
        }
        return true;
    }

    // Gauss-Jordan: whatever we do to the copy, we also do to the identity.
    // Fails if the matrix is not square or has no inverse.
    bool inverse(Matrix& result) const {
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

    // Square the matrix repeatedly so large powers are still fast
    bool power(long long x, Matrix& result) const {
        if (rows != cols || x < 1) return false;
        static Matrix base, temp;
        base = *this;
        result.setIdentity(rows);
        while (x > 0) {
            if (x % 2 == 1) { result.multiply(base, temp); result = temp; }
            x /= 2;
            if (x > 0) { base.multiply(base, temp); base = temp; }
        }
        return true;
    }

    // A / B means A * inverse(B)
    bool divide(const Matrix& o, Matrix& result) const {
        static Matrix inv;
        if (!o.inverse(inv)) return false;
        return multiply(inv, result);
    }
};

// The power must be a positive whole number
bool parsePower(const string& line, long long& x) {
    string s = trim(line);
    if (!s.empty() && s[0] == '+') s.erase(0, 1);
    if (s.empty() || s.size() > 18) return false;
    x = 0;
    for (size_t i = 0; i < s.size(); i++) {
        if (!isdigit((unsigned char)s[i])) return false;
        x = x * 10 + (s[i] - '0');
    }
    return x > 0;
}

// Reads the next non-empty line
bool nextLine(string& line) {
    while (getline(cin, line)) {
        line = trim(line);
        if (!line.empty()) return true;
    }
    return false;
}

int fail() {
    cout << "ERROR";
    return 0;
}

#ifndef UNIT_TEST
int main() {
    // first matrix, then the operator, then whatever that operator needs
    static Matrix a, b, result;
    string line, op;

    if (!nextLine(line) || !a.parse(line)) return fail();
    if (!nextLine(op) || op.size() != 1 || string("+-*/^TDI").find(op[0]) == string::npos)
        return fail();

    long long x = 0;
    if (string("+-*/").find(op[0]) != string::npos) {
        if (!nextLine(line) || !b.parse(line)) return fail();
    } else if (op == "^") {
        if (!nextLine(line) || !parsePower(line, x)) return fail();
    }

    bool ok = true;
    Complex det;
    switch (op[0]) {
        case '+': ok = a.add(b, result); break;
        case '-': ok = a.subtract(b, result); break;
        case '*': ok = a.multiply(b, result); break;
        case '/': ok = a.divide(b, result); break;
        case '^': ok = a.power(x, result); break;
        case 'T': a.transpose(result); break;
        case 'I': ok = a.inverse(result); break;
        case 'D': ok = a.determinant(det); break;
    }
    if (!ok) return fail();
    cout << (op == "D" ? formatComplex(det) : result.toString());
    return 0;
}
#endif
