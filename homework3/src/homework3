#include <iostream>
#include <cmath>
using namespace std;

// 多項式每一項的資料結構
struct Term {
    int coef; // 係數
    int exp;  // 指數
};

// 前置宣告
template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class Polynomial;

// ==========================================
// 1. ChainNode 類別模板
// ==========================================
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    friend class Polynomial<T>;
private:
    T data;
    ChainNode<T>* link;
public:
    ChainNode() : link(nullptr) {}
    ChainNode(const T& element, ChainNode<T>* next = nullptr)
        : data(element), link(next) {}
};

// ==========================================
// 2. ChainIterator 類別模板
// ==========================================
template <class T>
class ChainIterator {
private:
    ChainNode<T>* current;
public:
    ChainIterator(ChainNode<T>* startNode = nullptr) : current(startNode) {}

    T& operator*() const { return current->data; }
    T* operator->() const { return &current->data; }

    // 前置遞增 ++it
    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }

    // 後置遞增 it++
    ChainIterator operator++(int) {
        ChainIterator old = *this;
        current = current->link;
        return old;
    }

    bool operator!=(const ChainIterator right) const {
        return current != right.current;
    }
    bool operator==(const ChainIterator right) const {
        return current == right.current;
    }
};

// ==========================================
// 3. Chain 類別模板 (基礎鏈結串列)
// ==========================================
template <class T>
class Chain {
    friend class Polynomial<T>;
public:
    typedef ChainIterator<T> iterator;

    Chain() : first(nullptr) {}
    
    iterator Begin() const { return iterator(first); }
    iterator End() const { return iterator(nullptr); }

protected:
    ChainNode<T>* first;
};

// ==========================================
// 4. Polynomial 類別模板 (帶標頭節點的環狀串列 + Available List)
// ==========================================
template <class T>
class Polynomial {
private:
    ChainNode<Term>* header; // 標頭節點
    static ChainNode<Term>* av; // 5. Available Lists (可用空間串列指標)

    // 向 Available List 取得一個新節點
    ChainNode<Term>* GetNode() {
        ChainNode<Term>* x;
        if (av != nullptr) {
            x = av;
            av = av->link;
        } else {
            x = new ChainNode<Term>();
        }
        return x;
    }

    // 將整條環狀串列在 O(1) 時間歸還給 Available List
    void RetChain(ChainNode<Term>*& head) {
        if (head != nullptr) {
            ChainNode<Term>* last = head;
            while (last->link != head) {
                last = last->link;
            }
            last->link = av;
            av = head;
            head = nullptr;
        }
    }

    // 在串列尾端新增一項
    void AppendTerm(ChainNode<Term>*& last, int c, int e) {
        if (c == 0) return; // 係數為 0 不儲存
        ChainNode<Term>* newNode = GetNode();
        newNode->data.coef = c;
        newNode->data.exp = e;
        newNode->link = header; // 維持環狀
        last->link = newNode;
        last = newNode;
    }

public:
    typedef ChainIterator<Term> iterator;

    // 預設建構子：建立標頭節點 (exp = -1) 並指向自己
    Polynomial() {
        header = GetNode();
        header->data.coef = 0;
        header->data.exp = -1;
        header->link = header;
    }

    // (c) Copy Constructor
    Polynomial(const Polynomial<T>& a) {
        header = GetNode();
        header->data.coef = 0;
        header->data.exp = -1;
        header->link = header;

        ChainNode<Term>* last = header;
        for (iterator it = a.Begin(); it != a.End(); ++it) {
            AppendTerm(last, it->coef, it->exp);
        }
    }

    // (d) Assignment Operator
    const Polynomial<T>& operator=(const Polynomial<T>& a) {
        if (this != &a) {
            // 先清空原本的節點並歸還給 av
            RetChain(header);

            // 重新初始化標頭節點並複製 a
            header = GetNode();
            header->data.coef = 0;
            header->data.exp = -1;
            header->link = header;

            ChainNode<Term>* last = header;
            for (iterator it = a.Begin(); it != a.End(); ++it) {
                AppendTerm(last, it->coef, it->exp);
            }
        }
        return *this;
    }

    // (e) Destructor
    ~Polynomial() {
        RetChain(header);
    }

    // 提供給外部走訪的 Begin 與 End (繞過 header)
    iterator Begin() const { return iterator(header->link); }
    iterator End() const { return iterator(header); }

    // (f) Addition: *this + b
    Polynomial<T> operator+(const Polynomial<T>& b) const {
        Polynomial<T> c;
        ChainNode<Term>* lastC = c.header;
        iterator itA = this->Begin();
        iterator itB = b.Begin();

        while (itA != this->End() && itB != b.End()) {
            if (itA->exp == itB->exp) {
                int sum = itA->coef + itB->coef;
                if (sum != 0) c.AppendTerm(lastC, sum, itA->exp);
                ++itA;
                ++itB;
            } else if (itA->exp > itB->exp) {
                c.AppendTerm(lastC, itA->coef, itA->exp);
                ++itA;
            } else {
                c.AppendTerm(lastC, itB->coef, itB->exp);
                ++itB;
            }
        }
        // 處理剩餘的項
        while (itA != this->End()) {
            c.AppendTerm(lastC, itA->coef, itA->exp);
            ++itA;
        }
        while (itB != b.End()) {
            c.AppendTerm(lastC, itB->coef, itB->exp);
            ++itB;
        }
        return c;
    }

    // (g) Subtraction: *this - b
    Polynomial<T> operator-(const Polynomial<T>& b) const {
        Polynomial<T> c;
        ChainNode<Term>* lastC = c.header;
        iterator itA = this->Begin();
        iterator itB = b.Begin();

        while (itA != this->End() && itB != b.End()) {
            if (itA->exp == itB->exp) {
                int diff = itA->coef - itB->coef;
                if (diff != 0) c.AppendTerm(lastC, diff, itA->exp);
                ++itA;
                ++itB;
            } else if (itA->exp > itB->exp) {
                c.AppendTerm(lastC, itA->coef, itA->exp);
                ++itA;
            } else {
                c.AppendTerm(lastC, -itB->coef, itB->exp);
                ++itB;
            }
        }
        while (itA != this->End()) {
            c.AppendTerm(lastC, itA->coef, itA->exp);
            ++itA;
        }
        while (itB != b.End()) {
            c.AppendTerm(lastC, -itB->coef, itB->exp);
            ++itB;
        }
        return c;
    }

    // (h) Multiplication: *this * b
    Polynomial<T> operator*(const Polynomial<T>& b) const {
        Polynomial<T> result;
        for (iterator itA = this->Begin(); itA != this->End(); ++itA) {
            Polynomial<T> temp;
            ChainNode<Term>* lastTemp = temp.header;
            for (iterator itB = b.Begin(); itB != b.End(); ++itB) {
                temp.AppendTerm(lastTemp, itA->coef * itB->coef, itA->exp + itB->exp);
            }
            result = result + temp; // 累加各項乘積
        }
        return result;
    }

    // (i) Evaluate: 計算多項式在 x 點的值
    float Evaluate(float x) const {
        float sum = 0.0f;
        for (iterator it = Begin(); it != End(); ++it) {
            sum += it->coef * pow(x, it->exp);
        }
        return sum;
    }

    // (a) 輸入運算子 >>
    friend istream& operator>>(istream& is, Polynomial<T>& x) {
        // 讀取前先清空原有內容
        x.RetChain(x.header);
        x.header = x.GetNode();
        x.header->data.coef = 0;
        x.header->data.exp = -1;
        x.header->link = x.header;

        int n;
        if (!(is >> n)) return is; // 讀取項數 n

        ChainNode<Term>* last = x.header;
        for (int i = 0; i < n; ++i) {
            int c, e;
            is >> c >> e;
            x.AppendTerm(last, c, e);
        }
        return is;
    }

    // (b) 輸出運算子 <<
    friend ostream& operator<<(ostream& os, const Polynomial<T>& x) {
        // 計算總項數 n
        int count = 0;
        for (iterator it = x.Begin(); it != x.End(); ++it) {
            count++;
        }

        // 依題目外部格式輸出: n c1 e1 c2 e2 ...
        os << count;
        for (iterator it = x.Begin(); it != x.End(); ++it) {
            os << " " << it->coef << " " << it->exp;
        }
        return os;
    }
};

// 初始化靜態成員 av
template <class T>
ChainNode<Term>* Polynomial<T>::av = nullptr;

// ==========================================
// 測試主程式
// ==========================================
int main() {
    Polynomial<int> p1, p2;

    cout << "請輸入多項式 P1 (格式: 項數 n c1 e1 c2 e2 ...): ";
    // 範例輸入: 3 3 4 2 2 1 0  (代表 3x^4 + 2x^2 + 1)
    cin >> p1;

    cout << "請輸入多項式 P2 (格式: 項數 n c1 e1 c2 e2 ...): ";
    // 範例輸入: 2 5 2 -1 0     (代表 5x^2 - 1)
    cin >> p2;

    cout << "\nP1 外部表示: " << p1 << endl;
    cout << "P2 外部表示: " << p2 << endl;

    Polynomial<int> pAdd = p1 + p2;
    Polynomial<int> pSub = p1 - p2;
    Polynomial<int> pMul = p1 * p2;

    cout << "P1 + P2    : " << pAdd << endl;
    cout << "P1 - P2    : " << pSub << endl;
    cout << "P1 * P2    : " << pMul << endl;

    float xVal = 2.0f;
    cout << "P1(" << xVal << ")   = " << p1.Evaluate(xVal) << endl;

    return 0;
}
