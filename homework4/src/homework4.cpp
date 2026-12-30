#include <iostream>
using namespace std;

class Matrix;

struct MatrixNode {
    MatrixNode* down;
    MatrixNode* right;
    int row;
    int col;
    int value;
};

class Matrix {
private:
    MatrixNode* head;
    static MatrixNode* av;

    static MatrixNode* getNode(int r, int c, int v) {
        MatrixNode* p;
        if (av != NULL) {
            p = av;
            av = av->right;
        } else {
            p = new MatrixNode;
        }
        p->row = r;
        p->col = c;
        p->value = v;
        p->right = NULL;
        p->down = NULL;
        return p;
    }

    static void retNode(MatrixNode* p) {
        p->right = av;
        av = p;
    }

    void clear() {
        if (head == NULL) return;
        MatrixNode* cur = head->right;
        while (cur != head) {
            MatrixNode* next = cur->right;
            retNode(cur);
            cur = next;
        }
        retNode(head);
        head = NULL;
    }

    void init(int r, int c) {
        head = getNode(r, c, 0);
        head->right = head;
        head->down = head;
    }

    void insertDown(MatrixNode* node) {
        MatrixNode* prev = head;
        MatrixNode* cur = head->down;
        while (cur != head) {
            if (cur->col > node->col || (cur->col == node->col && cur->row > node->row))
                break;
            prev = cur;
            cur = cur->down;
        }
        prev->down = node;
        node->down = cur;
    }

    void addNode(MatrixNode*& last, int r, int c, int v) {
        if (v == 0) return;
        MatrixNode* node = getNode(r, c, v);
        last->right = node;
        node->right = head;
        last = node;
        insertDown(node);
    }

    void copyFrom(const Matrix& a) {
        init(a.head->row, a.head->col);
        MatrixNode* last = head;
        MatrixNode* cur = a.head->right;
        while (cur != a.head) {
            addNode(last, cur->row, cur->col, cur->value);
            cur = cur->right;
        }
    }

    MatrixNode* firstInRow(int r) const {
        MatrixNode* p = head->right;
        while (p != head && p->row < r)
            p = p->right;
        if (p != head && p->row == r) return p;
        return head;
    }

    MatrixNode* firstInCol(int c) const {
        MatrixNode* p = head->down;
        while (p != head && p->col < c)
            p = p->down;
        if (p != head && p->col == c) return p;
        return head;
    }

    Matrix combine(const Matrix& b, int sign) const {
        if (head->row != b.head->row || head->col != b.head->col) {
            cout << "維度不同，不能做加減！" << endl;
            return Matrix(0, 0);
        }
        Matrix res(head->row, head->col);
        MatrixNode* last = res.head;
        MatrixNode* p = head->right;
        MatrixNode* q = b.head->right;

        while (p != head && q != b.head) {
            if (p->row < q->row || (p->row == q->row && p->col < q->col)) {
                res.addNode(last, p->row, p->col, p->value);
                p = p->right;
            } else if (q->row < p->row || (q->row == p->row && q->col < p->col)) {
                res.addNode(last, q->row, q->col, sign * q->value);
                q = q->right;
            } else {
                res.addNode(last, p->row, p->col, p->value + sign * q->value);
                p = p->right;
                q = q->right;
            }
        }
        while (p != head) {
            res.addNode(last, p->row, p->col, p->value);
            p = p->right;
        }
        while (q != b.head) {
            res.addNode(last, q->row, q->col, sign * q->value);
            q = q->right;
        }
        return res;
    }

public:
    Matrix(int r = 0, int c = 0) {
        init(r, c);
    }

    Matrix(const Matrix& a) {
        copyFrom(a);
    }

    Matrix& operator=(const Matrix& a) {
        if (this != &a) {
            clear();
            copyFrom(a);
        }
        return *this;
    }

    ~Matrix() {
        clear();
    }

    Matrix operator+(const Matrix& b) const {
        return combine(b, 1);
    }

    Matrix operator-(const Matrix& b) const {
        return combine(b, -1);
    }

    Matrix Transpose() const {
        Matrix res(head->col, head->row);
        MatrixNode* last = res.head;
        MatrixNode* cur = head->down;
        while (cur != head) {
            res.addNode(last, cur->col, cur->row, cur->value);
            cur = cur->down;
        }
        return res;
    }

    Matrix operator*(const Matrix& b) const {
        if (head->col != b.head->row) {
            cout << "維度不符合，不能相乘！" << endl;
            return Matrix(0, 0);
        }
        Matrix res(head->row, b.head->col);
        MatrixNode* last = res.head;

        for (int i = 0; i < head->row; i++) {
            MatrixNode* rowStart = firstInRow(i);
            if (rowStart == head) continue;

            for (int j = 0; j < b.head->col; j++) {
                MatrixNode* pa = rowStart;
                MatrixNode* pb = b.firstInCol(j);
                int sum = 0;

                while (pa != head && pa->row == i && pb != b.head && pb->col == j) {
                    if (pa->col < pb->row) {
                        pa = pa->right;
                    } else if (pa->col > pb->row) {
                        pb = pb->down;
                    } else {
                        sum += pa->value * pb->value;
                        pa = pa->right;
                        pb = pb->down;
                    }
                }
                res.addNode(last, i, j, sum);
            }
        }
        return res;
    }

    friend istream& operator>>(istream& is, Matrix& m) {
        m.clear();
        int rows = 0, cols = 0, n = 0;
        is >> rows >> cols >> n;
        m.init(rows, cols);

        MatrixNode* last = m.head;
        for (int i = 0; i < n; i++) {
            int r, c, v;
            is >> r >> c >> v;
            if (r < 0 || r >= rows || c < 0 || c >= cols) {
                cout << "位置超出範圍，忽略這一項！" << endl;
                continue;
            }
            if (last != m.head && (r < last->row || (r == last->row && c <= last->col))) {
                cout << "請依照列、行由小到大輸入，忽略這一項！" << endl;
                continue;
            }
            m.addNode(last, r, c, v);
        }
        return is;
    }

    friend ostream& operator<<(ostream& os, const Matrix& m) {
        MatrixNode* cur = m.head->right;
        for (int i = 0; i < m.head->row; i++) {
            for (int j = 0; j < m.head->col; j++) {
                if (cur != m.head && cur->row == i && cur->col == j) {
                    os << cur->value << " ";
                    cur = cur->right;
                } else {
                    os << "0 ";
                }
            }
            os << endl;
        }
        return os;
    }
};

MatrixNode* Matrix::av = NULL;

int main() {
    Matrix A, B;
    int choice;

    cout << "Enter A (rows cols n, then r c v):" << endl;
    cin >> A;
    cout << "Enter B (rows cols n, then r c v):" << endl;
    cin >> B;

    while (true) {
        cout << "\n1. A + B" << endl;
        cout << "2. A - B" << endl;
        cout << "3. A * B" << endl;
        cout << "4. Transpose" << endl;
        cout << "5. Show A and B" << endl;
        cout << "0. Exit" << endl;
        cout << "Choose: ";
        if (!(cin >> choice)) break;

        if (choice == 0) {
            break;
        }

        switch (choice) {
        case 1:
            cout << (A + B);
            break;
        case 2:
            cout << (A - B);
            break;
        case 3:
            cout << (A * B);
            break;
        case 4:
            cout << "A Transpose:\n" << A.Transpose();
            cout << "B Transpose:\n" << B.Transpose();
            break;
        case 5:
            cout << "A:\n" << A;
            cout << "B:\n" << B;
            break;
        default:
            cout << "Invalid choice!" << endl;
            break;
        }
    }
    return 0;
}
