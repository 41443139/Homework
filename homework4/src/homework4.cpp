#include <iostream>
using namespace std;

class Matrix;

class MatrixNode {
    friend class Matrix;
    friend istream& operator>>(istream& is, Matrix& m);
    friend ostream& operator<<(ostream& os, const Matrix& m);

private:
    MatrixNode* down;
    MatrixNode* right;
    int row;
    int col;
    int value;

public:
    MatrixNode(int r = 0, int c = 0, int v = 0) {
        row = r;
        col = c;
        value = v;
        right = NULL;
        down = NULL;
    }
};

class Matrix {
private:
    MatrixNode* head;
    static MatrixNode* av;

    static MatrixNode* getNode(int r = 0, int c = 0, int v = 0) {
        if (av != NULL) {
            MatrixNode* temp = av;
            av = av->right;
            temp->row = r;
            temp->col = c;
            temp->value = v;
            temp->right = NULL;
            temp->down = NULL;
            return temp;
        }
        return new MatrixNode(r, c, v);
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
            if (cur->col > node->col || (cur->col == node->col && cur->row > node->row)) {
                break;
            }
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

public:
    Matrix(int r = 0, int c = 0) {
        init(r, c);
    }
    Matrix(const Matrix& a) {
        init(a.head->row, a.head->col);
        MatrixNode* last = head;
        MatrixNode* cur = a.head->right;
        while (cur != a.head) {
            addNode(last, cur->row, cur->col, cur->value);
            cur = cur->right;
        }
    }
    Matrix& operator=(const Matrix& a) {
        if (this == &a) return *this;
        clear();
        init(a.head->row, a.head->col);
        MatrixNode* last = head;
        MatrixNode* cur = a.head->right;
        while (cur != a.head) {
            addNode(last, cur->row, cur->col, cur->value);
            cur = cur->right;
        }
        return *this;
    }

    // (e) Destructor
    ~Matrix() {
        clear();
    }

    // (f) A + B
    Matrix operator+(const Matrix& b) const {
        if (head->row != b.head->row || head->col != b.head->col) {
            cout << "維度不同，不能相加！" << endl;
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
            }
            else if (p->row > q->row || (p->row == q->row && p->col > q->col)) {
                res.addNode(last, q->row, q->col, q->value);
                q = q->right;
            }
            else {
                res.addNode(last, p->row, p->col, p->value + q->value);
                p = p->right;
                q = q->right;
            }
        }
        while (p != head) {
            res.addNode(last, p->row, p->col, p->value);
            p = p->right;
        }
        while (q != b.head) {
            res.addNode(last, q->row, q->col, q->value);
            q = q->right;
        }
        return res;
    }

    // (g) A - B
    Matrix operator-(const Matrix& b) const {
        if (head->row != b.head->row || head->col != b.head->col) {
            cout << "維度不同，不能相減！" << endl;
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
            }
            else if (p->row > q->row || (p->row == q->row && p->col > q->col)) {
                res.addNode(last, q->row, q->col, -q->value);
                q = q->right;
            }
            else {
                res.addNode(last, p->row, p->col, p->value - q->value);
                p = p->right;
                q = q->right;
            }
        }
        while (p != head) {
            res.addNode(last, p->row, p->col, p->value);
            p = p->right;
        }
        while (q != b.head) {
            res.addNode(last, q->row, q->col, -q->value);
            q = q->right;
        }
        return res;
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
        Matrix bt = b.Transpose();
        Matrix res(head->row, b.head->col);
        MatrixNode* last = res.head;

        MatrixNode* p = head->right;
        while (p != head) {
            int curRow = p->row;
            MatrixNode* rowStart = p;
            MatrixNode* rowEnd = p;
            while (rowEnd != head && rowEnd->row == curRow) {
                rowEnd = rowEnd->right;
            }

            MatrixNode* q = bt.head->right;
            while (q != bt.head) {
                int curCol = q->row;
                MatrixNode* pa = rowStart;
                MatrixNode* pb = q;
                int sum = 0;
                while (pa != rowEnd && pb != bt.head && pb->row == curCol) {
                    if (pa->col < pb->col) {
                        pa = pa->right;
                    }
                    else if (pa->col > pb->col) {
                        pb = pb->right;
                    }
                    else {
                        sum += pa->value * pb->value;
                        pa = pa->right;
                        pb = pb->right;
                    }
                }
                res.addNode(last, curRow, curCol, sum);
                while (q != bt.head && q->row == curCol) {
                    q = q->right;
                }
            }
            p = rowEnd;
        }
        return res;
    }
    friend istream& operator>>(istream& is, Matrix& m) {
        m.clear();
        int rows, cols, n;
        is >> rows >> cols >> n;
        m.init(rows, cols);

        MatrixNode* last = m.head;
        for (int i = 0; i < n; i++) {
            int r, c, v;
            is >> r >> c >> v;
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
                }
                else {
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

    // 一開始就先輸入 A 跟 B
    cout << "Enter A (rows cols n, then r c v):" << endl;
    cin >> A;
    cout << "Enter B (rows cols n, then r c v):" << endl;
    cin >> B;

    while (true) {
        cout << "\n1. (A + B)" << endl;
        cout << "2. (A - B)" << endl;
        cout << "3. (A * B)" << endl;
        cout << "4. Transpose" << endl;
        cout << "5. Show A and B" << endl;
        cout << "0. Exit" << endl;
        cout << "Choose: ";
        cin >> choice;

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
            cout << A << endl;
            cout << B << endl;
            break;
        default:
            cout << "Invalid choice!" << endl;
            break;
        }
    }
    return 0;
} 
