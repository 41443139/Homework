#include <iostream>
using namespace std;

class Matrix;

// 節點結構：存放 row, col, value 跟 right, down 兩個指標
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
    MatrixNode* head;          // 共用的表頭節點（row 存總列數, col 存總行數）
    static MatrixNode* av;     // 可用空間串列 (available-space list)

    // 從 av 拿節點，沒有就 new 一個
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

    // 把節點丟回 av
    static void retNode(MatrixNode* p) {
        p->right = av;
        av = p;
    }

    // 清空整張矩陣（把節點都還給 av）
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

    // 建立空的 head 環狀結構
    void init(int r, int c) {
        head = getNode(r, c, 0);
        head->right = head;
        head->down = head;
    }

    // 把節點插到 col 串列（down 方向，按 col -> row 排好）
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

    // 在列串列尾端接上一個新節點（同時串好 down）
    void addNode(MatrixNode*& last, int r, int c, int v) {
        if (v == 0) return;
        MatrixNode* node = getNode(r, c, v);
        last->right = node;
        node->right = head;
        last = node;
        insertDown(node);
    }

public:
    // 預設建構子
    Matrix(int r = 0, int c = 0) {
        init(r, c);
    }

    // (c) Copy Constructor
    Matrix(const Matrix& a) {
        init(a.head->row, a.head->col);
        MatrixNode* last = head;
        MatrixNode* cur = a.head->right;
        while (cur != a.head) {
            addNode(last, cur->row, cur->col, cur->value);
            cur = cur->right;
        }
    }

    // (d) Assignment Operator
    Matrix& operator=(const Matrix& a) {
        if (this == &a) return *this; // 避免自己指派給自己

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

    // (f) 矩陣相加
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
            } else if (p->row > q->row || (p->row == q->row && p->col > q->col)) {
                res.addNode(last, q->row, q->col, q->value);
                q = q->right;
            } else {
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

    // (g) 矩陣相減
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
            } else if (p->row > q->row || (p->row == q->row && p->col > q->col)) {
                res.addNode(last, q->row, q->col, -q->value);
                q = q->right;
            } else {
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

    // (i) 轉置矩陣 Transpose
    Matrix Transpose() const {
        Matrix res(head->col, head->row);
        MatrixNode* last = res.head;

        // 沿著 down 走，剛好就是 col -> row 的順序，直接把 row 跟 col 交換存
        MatrixNode* cur = head->down;
        while (cur != head) {
            res.addNode(last, cur->col, cur->row, cur->value);
            cur = cur->down;
        }
        return res;
    }

    // (h) 矩陣相乘
    Matrix operator*(const Matrix& b) const {
        if (head->col != b.head->row) {
            cout << "維度不符合，不能相乘！" << endl;
            return Matrix(0, 0);
        }

        // 先把 b 轉置，這樣 b 的 col 就會變成 row，比較好跟 a 的 row 做內積
        Matrix bt = b.Transpose();
        Matrix res(head->row, b.head->col);
        MatrixNode* last = res.head;

        MatrixNode* p = head->right;
        while (p != head) {
            int curRow = p->row;
            MatrixNode* rowStart = p;

            // 先找出這一 row 的終點
            MatrixNode* rowEnd = p;
            while (rowEnd != head && rowEnd->row == curRow) {
                rowEnd = rowEnd->right;
            }

            MatrixNode* q = bt.head->right;
            while (q != bt.head) {
                int curCol = q->row; // bt 的 row 就是原本 b 的 col
                MatrixNode* pa = rowStart;
                MatrixNode* pb = q;
                int sum = 0;

                // 做內積
                while (pa != rowEnd && pb != bt.head && pb->row == curCol) {
                    if (pa->col < pb->col) {
                        pa = pa->right;
                    } else if (pa->col > pb->col) {
                        pb = pb->right;
                    } else {
                        sum += pa->value * pb->value;
                        pa = pa->right;
                        pb = pb->right;
                    }
                }
                res.addNode(last, curRow, curCol, sum);

                // 跳到 bt 的下一 row
                while (q != bt.head && q->row == curCol) {
                    q = q->right;
                }
            }
            p = rowEnd;
        }
        return res;
    }

    // (a) 讀入矩陣 >>
    friend istream& operator>>(istream& is, Matrix& m) {
        m.clear();
        int rows, cols, n;
        is >> rows >> cols >> n; // 先讀維度跟非零項個數
        m.init(rows, cols);

        MatrixNode* last = m.head;
        for (int i = 0; i < n; i++) {
            int r, c, v;
            is >> r >> c >> v;
            m.addNode(last, r, c, v);
        }
        return is;
    }

    // (b) 輸出矩陣 <<
    friend ostream& operator<<(ostream& os, const Matrix& m) {
        os << m.head->row << " x " << m.head->col << endl;
        MatrixNode* cur = m.head->right;
        while (cur != m.head) {
            os << "(" << cur->row << ", " << cur->col << ", " << cur->value << ")" << endl;
            cur = cur->right;
        }
        return os;
    }
};

// 初始化 static 成員
MatrixNode* Matrix::av = NULL;

int main() {
    Matrix A, B;
    bool hasA = false, hasB = false;
    int choice;

    while (true) {
        cout << "\n========== 稀疏矩陣選單 ==========" << endl;
        cout << "1. 輸入矩陣 A" << endl;
        cout << "2. 輸入矩陣 B" << endl;
        cout << "3. 顯示矩陣 A 與 B" << endl;
        cout << "4. A + B" << endl;
        cout << "5. A - B" << endl;
        cout << "6. A * B" << endl;
        cout << "7. 轉置矩陣 A (Transpose)" << endl;
        cout << "8. 轉置矩陣 B (Transpose)" << endl;
        cout << "9. 複製測試 (C = A)" << endl;
        cout << "0. 離開" << endl;
        cout << "==================================" << endl;
        cout << "請輸入功能編號: ";
        cin >> choice;

        if (choice == 0) {
            cout << "程式結束！" << endl;
            break;
        }

        switch (choice) {
            case 1:
                cout << "請輸入 A (格式: rows cols n，接著輸入 n 行 r c v):" << endl;
                cin >> A;
                hasA = true;
                cout << "矩陣 A 輸入完成！" << endl;
                break;

            case 2:
                cout << "請輸入 B (格式: rows cols n，接著輸入 n 行 r c v):" << endl;
                cin >> B;
                hasB = true;
                cout << "矩陣 B 輸入完成！" << endl;
                break;

            case 3:
                if (hasA) cout << "\n[A]\n" << A;
                else cout << "尚未輸入矩陣 A！" << endl;

                if (hasB) cout << "\n[B]\n" << B;
                else cout << "尚未輸入矩陣 B！" << endl;
                break;

            case 4:
                if (!hasA || !hasB) {
                    cout << "請先輸入矩陣 A 與 B！" << endl;
                    break;
                }
                cout << "\n[A + B]\n" << (A + B);
                break;

            case 5:
                if (!hasA || !hasB) {
                    cout << "請先輸入矩陣 A 與 B！" << endl;
                    break;
                }
                cout << "\n[A - B]\n" << (A - B);
                break;

            case 6:
                if (!hasA || !hasB) {
                    cout << "請先輸入矩陣 A 與 B！" << endl;
                    break;
                }
                cout << "\n[A * B]\n" << (A * B);
                break;

            case 7:
                if (!hasA) {
                    cout << "請先輸入矩陣 A！" << endl;
                    break;
                }
                cout << "\n[A Transpose]\n" << A.Transpose();
                break;

            case 8:
                if (!hasB) {
                    cout << "請先輸入矩陣 B！" << endl;
                    break;
                }
                cout << "\n[B Transpose]\n" << B.Transpose();
                break;

            case 9: {
                if (!hasA) {
                    cout << "請先輸入矩陣 A！" << endl;
                    break;
                }
                Matrix C(A); // 測試 Copy Constructor
                Matrix D;
                D = A;       // 測試 Assignment Operator
                cout << "\n[複製測試 C(A)]\n" << C;
                cout << "\n[指派測試 D = A]\n" << D;
                break;
            }

            default:
                cout << "無效的選項，請重新輸入！" << endl;
                break;
        }
    }

    return 0;
}
