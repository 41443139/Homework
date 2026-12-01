#include <iostream>
#include <cmath>
using namespace std;
struct Term {
    int coef;
    int exp;
};
template <class T>
class ChainNode {
public:
    T data;
    ChainNode<T>* link;

    ChainNode() { link = 0; }
    ChainNode(const T& e, ChainNode<T>* next = 0) {
        data = e;
        link = next;
    }
};
template <class T>
class ChainIterator {
private:
    ChainNode<T>* current;
public:
    ChainIterator(ChainNode<T>* p = 0) { current = p; }
    T& operator*() const { return current->data; }
    T* operator->() const { return &(current->data); }
    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }
    ChainIterator operator++(int) {
        ChainIterator old = *this;
        current = current->link;
        return old;
    }
    bool operator!=(const ChainIterator& r) const { return current != r.current; }
    bool operator==(const ChainIterator& r) const { return current == r.current; }
};
template <class T>
class Polynomial {
private:
    ChainNode<Term>* header;        /
    static ChainNode<Term>* av;   
    ChainNode<Term>* GetNode() {
        ChainNode<Term>* x;
        if (av != 0) {
            x = av;
            av = av->link;
        }
        else {
            x = new ChainNode<Term>;
        }
        return x;
    }
    void InitHeader() {
        header = GetNode();
        header->data.coef = 0;
        header->data.exp = -1;
        header->link = header; 
    }
    void RetChain() {
        if (header != 0) {
            ChainNode<Term>* last = header;
            while (last->link != header)
                last = last->link;
            last->link = av;
            av = header;
            header = 0;
        }
    }
    void Attach(ChainNode<Term>*& last, int c, int e) {
        if (c == 0) return;
        ChainNode<Term>* p = GetNode();
        p->data.coef = c;
        p->data.exp = e;
        p->link = header;        
        last->link = p;
        last = p;
    }
    void InsertTerm(int c, int e) {
        if (c == 0) return;

        ChainNode<Term>* prev = header;
        ChainNode<Term>* cur = header->link;
        while (cur != header && cur->data.exp > e) {
            prev = cur;
            cur = cur->link;
        }

        if (cur != header && cur->data.exp == e) {
            cur->data.coef += c;
            if (cur->data.coef == 0) {
                prev->link = cur->link;
                cur->link = av;
                av = cur;
            }
        }
        else {
            ChainNode<Term>* p = GetNode();
            p->data.coef = c;
            p->data.exp = e;
            p->link = cur;
            prev->link = p;
        }
    }

public:
    typedef ChainIterator<Term> iterator;

    iterator Begin() const { return iterator(header->link); }
    iterator End() const { return iterator(header); }
    Polynomial() {
        InitHeader();
    }
    Polynomial(const Polynomial<T>& a) {
        InitHeader();
        ChainNode<Term>* last = header;
        for (iterator it = a.Begin(); it != a.End(); ++it)
            Attach(last, it->coef, it->exp);
    }
    const Polynomial<T>& operator=(const Polynomial<T>& a) {
        if (this != &a) {
            RetChain();
            InitHeader();
            ChainNode<Term>* last = header;
            for (iterator it = a.Begin(); it != a.End(); ++it)
                Attach(last, it->coef, it->exp);
        }
        return *this;
    }
    ~Polynomial() {
        RetChain();
    }
    Polynomial<T> operator+(const Polynomial<T>& b) const {
        Polynomial<T> c;
        ChainNode<Term>* last = c.header;
        iterator pa = Begin();
        iterator pb = b.Begin();

        while (pa != End() && pb != b.End()) {
            if (pa->exp == pb->exp) {
                int sum = pa->coef + pb->coef;
                c.Attach(last, sum, pa->exp);  
                ++pa;
                ++pb;
            }
            else if (pa->exp > pb->exp) {
                c.Attach(last, pa->coef, pa->exp);
                ++pa;
            }
            else {
                c.Attach(last, pb->coef, pb->exp);
                ++pb;
            }
        }
        while (pa != End()) {
            c.Attach(last, pa->coef, pa->exp);
            ++pa;
        }
        while (pb != b.End()) {
            c.Attach(last, pb->coef, pb->exp);
            ++pb;
        }
        return c;
    }
    Polynomial<T> operator-(const Polynomial<T>& b) const {
        Polynomial<T> c;
        ChainNode<Term>* last = c.header;
        iterator pa = Begin();
        iterator pb = b.Begin();

        while (pa != End() && pb != b.End()) {
            if (pa->exp == pb->exp) {
                int diff = pa->coef - pb->coef;
                c.Attach(last, diff, pa->exp);
                ++pa;
                ++pb;
            }
            else if (pa->exp > pb->exp) {
                c.Attach(last, pa->coef, pa->exp);
                ++pa;
            }
            else {
                c.Attach(last, -(pb->coef), pb->exp);  
                ++pb;
            }
        }
        while (pa != End()) {
            c.Attach(last, pa->coef, pa->exp);
            ++pa;
        }
        while (pb != b.End()) {
            c.Attach(last, -(pb->coef), pb->exp);
            ++pb;
        }
        return c;
    }
    Polynomial<T> operator*(const Polynomial<T>& b) const {
        Polynomial<T> result;
        for (iterator pa = Begin(); pa != End(); ++pa) {
            Polynomial<T> temp;
            ChainNode<Term>* last = temp.header;
            for (iterator pb = b.Begin(); pb != b.End(); ++pb) {
                temp.Attach(last, pa->coef * pb->coef, pa->exp + pb->exp);
            }
            result = result + temp;
        }
        return result;
    }
    float Evaluate(float x) const {
        float sum = 0;
        for (iterator it = Begin(); it != End(); ++it) {
            sum = sum + it->coef * pow(x, it->exp);
        }
        return sum;
    }
    friend istream& operator>>(istream& is, Polynomial<T>& x) {
        x.RetChain();
        x.InitHeader();

        int n;
        is >> n;
        for (int i = 0; i < n; i++) {
            int c, e;
            is >> c >> e;
            x.InsertTerm(c, e);
        }
        return is;
    }
    friend ostream& operator<<(ostream& os, const Polynomial<T>& x) {
        if (x.Begin() == x.End()) {
            os << "0";
            return os;
        }

        bool first = true;   
        for (iterator it = x.Begin(); it != x.End(); ++it) {
            int c = it->coef;
            int e = it->exp;
            if (first) {
                if (c < 0) os << "-";
            }
            else {
                if (c < 0) os << " - ";
                else os << " + ";
            }
            int absC = c;
            if (c < 0) absC = -c;
            if (e == 0) {
                os << absC;
            }
            else {
                if (absC != 1) os << absC;
                os << "x";
                if (e != 1) os << "^" << e;
            }

            first = false;
        }
        return os;
    }
};
template <class T>
ChainNode<Term>* Polynomial<T>::av = 0;

int main() {
    Polynomial<int> p1, p2;

    cout << "請輸入多項式 P1 (格式: 項數 n c1 e1 c2 e2 ...): ";
    cin >> p1;
    cout << "請輸入多項式 P2 (格式: 項數 n c1 e1 c2 e2 ...): ";
    cin >> p2;

    cout << "\nP1 = " << p1 << endl;
    cout << "P2 = " << p2 << endl;

    Polynomial<int> pAdd = p1 + p2;
    Polynomial<int> pSub = p1 - p2;
    Polynomial<int> pMul = p1 * p2;

    cout << "P1 + P2 = " << pAdd << endl;
    cout << "P1 - P2 = " << pSub << endl;
    cout << "P1 * P2 = " << pMul << endl;

    float x = 2.0f;
    cout << "P1(" << x << ") = " << p1.Evaluate(x) << endl;

    return 0;
}
