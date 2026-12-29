# 41443139

**作業4**

## 解題說明

這題要我們用**鏈結串列**來做**稀疏矩陣（Sparse Matrix）**。稀疏矩陣就是大部分位置都是 0 的矩陣，如果用二維陣列存會浪費很多空間，所以這次只幫「不是 0 的位置」各開一個節點。每個節點記錄它的列號 `row`、行號 `col`、值 `value`，還有兩個指標：`right` 指向同一列的下一個節點，`down` 指向同一行的下一個節點。

矩陣最前面有一個 header 節點，它的 `row`、`col` 拿來存整個矩陣的列數跟行數。`right` 鏈從 header 出發，一列一列走完再接回 header；`down` 鏈也是從 header 出發，一行一行走完再接回 header，兩條都是環狀的。節點用完之後不直接丟掉，而是放進**可用空間串列（`av`）**，之後要新節點先從這裡拿。功能有加法、減法、乘法、轉置、輸入 `>>`、輸出 `<<`，還有複製建構子、`operator=`、解構子。

### 解題策略

1. 資料結構怎麼設計：
   - MatrixNode：矩陣的節點，有 `row`、`col`、`value`、`right`、`down`，全部設成 public（用 `struct`），這樣不用寫一堆 `friend`。
   - Matrix：裡面有一個 `head`（header 節點）跟一個 `static` 的 `av`。
   - `right` 鏈：照「列由小到大，同一列再行由小到大」排。
   - `down` 鏈：照「行由小到大，同一行再列由小到大」排。

2. 核心運算怎麼做：
   - 拿節點跟還節點（getNode / retNode）：`getNode` 先看 `av` 有沒有現成的，有就拿，沒有才 `new`；`retNode` 就是把節點掛回 `av`。`clear` 會把整個矩陣的節點（包含 header）全部還給 `av`。
   - 新增節點（addNode）：把新節點接在 `right` 鏈的尾端，再用 `insertDown` 插進 `down` 鏈的正確位置。值是 0 就不存。
   - 加法、減法（combine）：兩個矩陣的 `right` 鏈都是排好序的，所以像合併兩個排序好的串列，兩個指標一起往前走。同一個位置就把值相加，不同位置就先取比較前面的那個。減法其實就是「B 的值乘 -1 再相加」，所以我把加減合成一個函式，用 `sign`（1 或 -1）決定是加還是減。
   - 轉置（Transpose）：沿著 `down` 鏈走（也就是一行一行走），把每個節點 (r, c) 變成 (c, r) 加進新矩陣。因為原本的「一行一行」剛好是轉置後的「一列一列」，所以順序不用再排。
   - 乘法（`operator*`）：結果的第 (i, j) 項 = A 的第 i 列和 B 的第 j 行對應相乘再加起來。A 的第 i 列沿著 `right` 走，B 的第 j 行沿著 `down` 走，兩邊都是由小排到大，A 的行號和 B 的列號一樣才相乘，概念跟加法的合併一樣。

3. 輸入輸出運算子：
   - `operator>>`：先讀列數、行數、非零項數，再讀每一項的 (列, 行, 值)。每讀一項會先檢查位置有沒有超出範圍、順序有沒有照「列、行由小到大」，不對就印警告並忽略那一項。
   - `operator<<`：印成完整的矩陣，有存節點的位置印值，沒有存的位置印 0。

---

## 程式實作

以下是這次作業的完整 C++ 程式碼：

```cpp
#include <iostream>
using namespace std;

class Matrix;

// 矩陣的一個節點 = 一個非零的項
// right: 同一列的下一個節點(整條 right 鏈是「一列一列」的順序)
// down : 同一行的下一個節點(整條 down 鏈是「一行一行」的順序)
// 全部都是 public,比較好寫也比較好懂
struct MatrixNode {
    MatrixNode* down;
    MatrixNode* right;
    int row;
    int col;
    int value;
};

class Matrix {
private:
    MatrixNode* head;               // header 節點:row、col 存矩陣的列數、行數
    static MatrixNode* av;          // 可用空間串列 (available space list)

    // 取得一個節點:av 有的話先拿,沒有才 new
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

    // 把一個節點還給 av
    static void retNode(MatrixNode* p) {
        p->right = av;
        av = p;
    }

    // 把整個矩陣的節點(包含 header)全部還給 av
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

    // 建立一個 r x c 的空矩陣(只有 header,right 和 down 都指向自己)
    void init(int r, int c) {
        head = getNode(r, c, 0);
        head->right = head;
        head->down = head;
    }

    // 把 node 插進 down 鏈,順序是「先比行,再比列」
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

    // 在 right 鏈的尾端(last 後面)接一個新節點,同時也要插進 down 鏈
    // 值是 0 就不用存
    // 注意:一定要照「列、行由小到大」的順序呼叫
    void addNode(MatrixNode*& last, int r, int c, int v) {
        if (v == 0) return;
        MatrixNode* node = getNode(r, c, v);
        last->right = node;
        node->right = head;         // 最後一個節點要接回 header
        last = node;
        insertDown(node);
    }

    // 複製另一個矩陣的內容(建構子和 = 都會用到)
    void copyFrom(const Matrix& a) {
        init(a.head->row, a.head->col);
        MatrixNode* last = head;
        MatrixNode* cur = a.head->right;
        while (cur != a.head) {
            addNode(last, cur->row, cur->col, cur->value);
            cur = cur->right;
        }
    }

    // 找第 r 列的第一個節點,那一列全是 0 的話回傳 head
    MatrixNode* firstInRow(int r) const {
        MatrixNode* p = head->right;
        while (p != head && p->row < r)
            p = p->right;
        if (p != head && p->row == r) return p;
        return head;
    }

    // 找第 c 行的第一個節點,那一行全是 0 的話回傳 head
    MatrixNode* firstInCol(int c) const {
        MatrixNode* p = head->down;
        while (p != head && p->col < c)
            p = p->down;
        if (p != head && p->col == c) return p;
        return head;
    }

    // 加法和減法共用:sign 是 1 就是 A + B,是 -1 就是 A - B
    Matrix combine(const Matrix& b, int sign) const {
        if (head->row != b.head->row || head->col != b.head->col) {
            cout << "維度不同，不能做加減！" << endl;
            return Matrix(0, 0);
        }
        Matrix res(head->row, head->col);
        MatrixNode* last = res.head;
        MatrixNode* p = head->right;
        MatrixNode* q = b.head->right;

        // 兩條 right 鏈都是由小排到大,像合併兩個排序好的串列
        while (p != head && q != b.head) {
            if (p->row < q->row || (p->row == q->row && p->col < q->col)) {
                // p 的位置比較前面,B 在這個位置是 0
                res.addNode(last, p->row, p->col, p->value);
                p = p->right;
            } else if (q->row < p->row || (q->row == p->row && q->col < p->col)) {
                // q 的位置比較前面,A 在這個位置是 0
                res.addNode(last, q->row, q->col, sign * q->value);
                q = q->right;
            } else {
                // 同一個位置,兩個值相加(或相減)
                res.addNode(last, p->row, p->col, p->value + sign * q->value);
                p = p->right;
                q = q->right;
            }
        }
        // 其中一邊走完了,把另一邊剩下的接上去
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
    // 建構子
    Matrix(int r = 0, int c = 0) {
        init(r, c);
    }

    // 複製建構子
    Matrix(const Matrix& a) {
        copyFrom(a);
    }

    // 指定運算子
    Matrix& operator=(const Matrix& a) {
        if (this != &a) {
            clear();
            copyFrom(a);
        }
        return *this;
    }

    // 解構子
    ~Matrix() {
        clear();
    }

    // A + B
    Matrix operator+(const Matrix& b) const {
        return combine(b, 1);
    }

    // A - B
    Matrix operator-(const Matrix& b) const {
        return combine(b, -1);
    }

    // 轉置:原本的 (r, c) 變成 (c, r)
    // 沿著 down 走(一行一行),剛好就是轉置後「一列一列」的順序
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

    // A * B:結果的 (i, j) = A 的第 i 列 和 B 的第 j 行 對應相乘再相加
    Matrix operator*(const Matrix& b) const {
        if (head->col != b.head->row) {
            cout << "維度不符合，不能相乘！" << endl;
            return Matrix(0, 0);
        }
        Matrix res(head->row, b.head->col);
        MatrixNode* last = res.head;

        for (int i = 0; i < head->row; i++) {
            MatrixNode* rowStart = firstInRow(i);
            if (rowStart == head) continue;             // A 的這一列全是 0,結果也全是 0

            for (int j = 0; j < b.head->col; j++) {
                MatrixNode* pa = rowStart;              // 沿著 right 走 A 的第 i 列(行號由小到大)
                MatrixNode* pb = b.firstInCol(j);       // 沿著 down 走 B 的第 j 行(列號由小到大)
                int sum = 0;

                // A 的行號要和 B 的列號一樣才能相乘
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
                res.addNode(last, i, j, sum);           // sum 是 0 的話 addNode 會自己跳過
            }
        }
        return res;
    }

    // 輸入:先輸入 列數 行數 非零項數,再輸入每一項的 (列 行 值)
    // 要照「列由小到大,同一列再行由小到大」的順序輸入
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

    // 輸出:印成完整的矩陣,沒有存的位置就印 0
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

// static 成員要在外面初始化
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
```

---

## 效能分析

### 時間複雜度

設矩陣 $A$ 有 $R_a$ 列、$m$ 個非零項，矩陣 $B$ 有 $C_b$ 行、$n$ 個非零項，$k$ 是運算結果的非零項數：

- **新增節點（`addNode`）：** 接在 `right` 鏈尾端是一步，但 `insertDown` 每次都要從 header 開始沿著 `down` 鏈找位置，最壞要走完目前所有節點，所以建一個有 $k$ 個節點的矩陣總共是 **$O(k^2)$**。這也是下面幾項的主要成本。
- **加法、減法（`combine`）：** 兩個指標走完兩條 `right` 鏈是 $O(m + n)$，但是結果每個節點都要用 `addNode`，所以整體是 **$O((m + n)^2)$**。
- **轉置（`Transpose`）：** 走一遍 `down` 鏈是 $O(m)$，加上 `addNode` 的成本，整體是 **$O(m^2)$**。
- **乘法（`operator*`）：** 結果有 $R_a \times C_b$ 個位置要算。每個位置要找 B 那一行的起點（最壞 $O(n)$），再做一次合併走訪（最壞 $O(m + n)$），所以是 $O(R_a \cdot C_b \cdot (m + n))$，再加上結果用 `addNode` 建出來的 $O(k^2)$。
- **輸入（`operator>>`）：** 輸入 $k$ 項，每項都要 `insertDown`，最壞 **$O(k^2)$**。
- **輸出（`operator<<`）：** 要把每個位置都印出來，是 **$O(\text{列數} \times \text{行數})$**。
- **複製、解構：** 複製是把每個節點用 `addNode` 加一遍，**$O(m^2)$**；解構（`clear`）只要走一遍 `right` 鏈，**$O(m)$**。

這份程式為了好懂，`down` 鏈每次都從 header 開始找位置，所以有平方的成本。如果想再快一點，可以像課本一樣，為每一行再多準備一個 header 節點，這樣新節點可以直接接在那一行的尾端，就不用每次從頭找。

### 空間複雜度

- **節點空間：** 只幫非零項開節點，再加一個 header，所以一個矩陣是 **$O(m)$**。二維陣列則是 $O(\text{列數} \times \text{行數})$，所以越稀疏省越多。
- **節點重複利用：** 被釋放的節點會掛到 `av`，下次要用直接拿，不用再 `new`。像加減乘每次都會產生一個新矩陣、算完又丟掉，這樣就會一直重複使用同一批節點。
- **代價：** 每個節點除了資料還多存兩個指標，所以如果矩陣其實很滿（大部分都不是 0），用鏈結反而比陣列更浪費。

---

## 測試與驗證

### 測試案例

| 測試案例 | 矩陣 $A$ | 矩陣 $B$ | 測試功能 | 預期輸出 | 實際輸出 |
|:---|:---|:---|:---|:---|:---|
| **測試一** | $\begin{bmatrix}1&0&2\\0&3&0\\4&0&0\end{bmatrix}$ | $\begin{bmatrix}0&5&0\\6&0&0\\0&0&7\end{bmatrix}$ | 加、減、乘、轉置 | 加：$\begin{bmatrix}1&5&2\\6&3&0\\4&0&7\end{bmatrix}$<br>減：$\begin{bmatrix}1&-5&2\\-6&3&0\\4&0&-7\end{bmatrix}$<br>乘：$\begin{bmatrix}0&5&14\\18&0&0\\0&20&0\end{bmatrix}$<br>$A^T$：$\begin{bmatrix}1&0&4\\0&3&0\\2&0&0\end{bmatrix}$ | 加：`1 5 2 / 6 3 0 / 4 0 7`<br>減：`1 -5 2 / -6 3 0 / 4 0 -7`<br>乘：`0 5 14 / 18 0 0 / 0 20 0`<br>$A^T$：`1 0 4 / 0 3 0 / 2 0 0` |
| **測試二** | $\begin{bmatrix}1&0&2\\0&3&0\end{bmatrix}$ ($2 \times 3$) | $\begin{bmatrix}0&4\\5&0\\6&7\end{bmatrix}$ ($3 \times 2$) | 不是方陣的乘法、轉置 | 乘：$\begin{bmatrix}12&18\\15&0\end{bmatrix}$<br>$A^T$：$\begin{bmatrix}1&0\\0&3\\2&0\end{bmatrix}$<br>$B^T$：$\begin{bmatrix}0&5&6\\4&0&7\end{bmatrix}$ | 乘：`12 18 / 15 0`<br>$A^T$：`1 0 / 0 3 / 2 0`<br>$B^T$：`0 5 6 / 4 0 7` |
| **測試三** | $\begin{bmatrix}1&2\\0&3\end{bmatrix}$ | $\begin{bmatrix}-1&-2\\0&-3\end{bmatrix}$ | 相加剛好全消掉、相減 | 加：全是 0<br>減：$\begin{bmatrix}2&4\\0&6\end{bmatrix}$ | 加：`0 0 / 0 0`<br>減：`2 4 / 0 6` |
| **測試四** | $2 \times 3$ | $2 \times 2$ | 維度不合 | 加減：印「維度不同」<br>乘：印「維度不符合」 | `維度不同，不能做加減！`<br>`維度不符合，不能相乘！` |
| **測試五** | 全是 0 的 $2 \times 2$（非零項數 0） | $\begin{bmatrix}1&0\\0&1\end{bmatrix}$ | 空矩陣的運算 | 乘：全是 0<br>加：$\begin{bmatrix}1&0\\0&1\end{bmatrix}$ | 乘：`0 0 / 0 0`<br>加：`1 0 / 0 1` |
| **測試六** | 輸入 `(1,1,5)`、`(0,0,1)`、`(9,9,9)` 的 $2 \times 2$ | （不影響） | 輸入檢查 | 順序不對的、超出範圍的都被忽略並提示，$A$ 只剩 $(1,1)=5$ | 印出兩行警告，$A$ 顯示 `0 0 / 0 5` |

### 編譯與執行指令

```shell
$ g++ -std=c++17 -o matrix homework4.cpp
$ ./matrix
Enter A (rows cols n, then r c v):
3 3 4
0 0 1
0 2 2
1 1 3
2 0 4
Enter B (rows cols n, then r c v):
3 3 3
0 1 5
1 0 6
2 2 7

1. A + B
2. A - B
3. A * B
4. Transpose
5. Show A and B
0. Exit
Choose: 1
1 5 2 
6 3 0 
4 0 7 

（中間選單省略）
Choose: 3
0 5 14 
18 0 0 
0 20 0 
```

## 結論

1. **功能都能正常跑：** 加、減、乘、轉置、輸入輸出都算得對，維度不合的時候會提示而不是亂算，結果剛好變成 0 的位置也不會留下多餘的節點。
2. **稀疏矩陣的好處：** 只幫非零項開節點，矩陣越稀疏越省空間；搭配 `av` 讓節點重複使用，運算時一直產生又丟掉的暫存矩陣不用一直 `new`。
3. **有可以再改進的地方：** `down` 鏈每次都從 header 開始找位置，所以建矩陣的成本是平方。如果每一行多一個 header 節點，就可以更快。

---

## 申論及開發報告

### 稀疏矩陣實作差異

#### 1. 記憶體管理

- **二維陣列版（Array）：**
  直接開 `int a[列][行]`，寫起來最簡單，要什麼位置直接 `a[i][j]`。但是一個 $1000 \times 1000$ 的矩陣裡面如果只有幾十個非零項，也要開一百萬格，大部分都是 0，浪費很多記憶體。
- **鏈結版（Linked List）：**
  只幫非零項開節點，用多少開多少。代價是要存值之外還要多存列號、行號跟兩個指標，而且找某個位置要一個一個走過去，不能像陣列一樣直接跳過去。

#### 2. 為什麼要兩條鏈（`right` 和 `down`）

一開始我以為只要 `right` 一條就夠了，後來發現有些事情只用 `right` 做起來很麻煩：

- **轉置：** 轉置之後的「一列」就是原本的「一行」，所以要沿著 `down` 走，才能照轉置後的順序一個一個加進新矩陣。
- **乘法：** B 的「一行」要拿來跟 A 的「一列」做對應相乘，沿著 `down` 走就能直接取到 B 的第 j 行，不用另外轉置 B。
- **加減法、輸出：** 只需要 `right` 就夠了。

所以每個節點同時在兩條鏈上，`addNode` 才會一個節點先接到 `right` 尾端，再用 `insertDown` 插進 `down`。

#### 3. 深層複製

這題最容易出事的又是指標。矩陣的節點都是自己 `new` 出來的，如果沒有寫 **Copy Constructor**、**Assignment Operator（`operator=`）** 跟 **Destructor**，預設的淺層複製只會把 `head` 指標抄一份。兩個矩陣抓著同一串節點，其中一個被解構、節點被回收之後，另一個就指到已經被回收的節點，會出錯甚至當掉。所以這三個一定要一起寫（Rule of Three）。我另外把「複製內容」寫成 `copyFrom`，讓複製建構子跟 `operator=` 共用，就不會寫兩份一樣的程式碼。

#### 4. 輸入檢查

`addNode` 是直接把新節點接在 `right` 鏈的尾端，所以一定要照「列、行由小到大」的順序輸入，不然 `right` 鏈就不是排好的，後面的輸出、加減法都會出錯。為了避免這個問題，我在 `operator>>` 加了檢查：

| 比較項目 | 沒有檢查 | 有檢查 |
|:---|:---|:---|
| **測試輸入** | `2 2 2`，`(1,1,5)`、`(0,0,1)`（順序顛倒） | 同左 |
| **處理方式** | 照輸入順序接在尾端，`right` 鏈變成 (1,1) → (0,0)，不是排好的 | 發現 (0,0) 在 (1,1) 前面，印出警告並忽略 |
| **顯示 A** | `0 0 / 0 5`（(0,0) 的 1 不見了，使用者完全不知道為什麼） | `0 0 / 0 5`，而且有提示 `請依照列、行由小到大輸入，忽略這一項！` |
| **對後續運算的影響** | 鏈本身已經亂掉，後面的加減法、輸出都可能算錯 | 鏈一定是排好的，運算結果可靠 |

這個設計是犧牲一點彈性（一定要照順序輸入）來換簡單，如果想要什麼順序都能輸入，可以像上次的多項式一樣，改成「依位置排序插入」，只是 `right` 鏈也要像 `down` 鏈一樣用搜尋的方式插入。

#### 5. 心得總結

一開始我覺得稀疏矩陣就是把非零的存起來而已，真的寫了才發現指標比想像中多。每個節點要接兩條鏈，一個沒接好，輸出就缺東西，或是整個程式直接卡住。我印象最深的是 `addNode` 必須照順序呼叫，我自己測試的時候不小心把輸入順序打反，印出來的矩陣少了一個數字，卻也沒有任何錯誤訊息，花了一段時間才發現是 `right` 鏈沒排好，所以後來才加了輸入檢查。

另外加法跟減法一開始我寫了兩份幾乎一樣的程式，後來發現減法就是把 B 的值乘 -1，所以合成一個 `combine`，程式短很多，也比較不容易寫錯。乘法則是想到「A 的一列配 B 的一行」其實就是兩條排好序的鏈合併，跟加法的概念一樣，這樣就比較好懂。雖然最後效率不是最好（`insertDown` 每次都從頭找），但每個函式都能清楚說出它在做什麼，測試也都過了。
