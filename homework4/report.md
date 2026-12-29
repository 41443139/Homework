# 41443139

**作業4**

## 解題說明

這題就是要用**鏈結串列**來做**稀疏矩陣（Sparse Matrix）**。稀疏矩陣的意思是矩陣裡面大部分都是 0，如果還用二維陣列存，等於一堆 0 在佔記憶體，很浪費。所以這次我們只幫「不是 0 的位置」開節點，每個節點記三個東西：列號 `row`、行號 `col`、值 `value`，再加兩個指標：`right` 指到同一列的下一個節點，`down` 指到同一行的下一個節點。

整個矩陣最前面有一個 header 節點，它的 `row`、`col` 不是座標，而是拿來存整個矩陣有幾列、幾行。`right` 鏈從 header 出發，一列一列走完再接回 header；`down` 鏈也是從 header 出發，一行一行走完再接回 header，兩條都是繞成一圈的。節點用完不會直接丟掉，而是掛到**可用空間串列（`av`）**，下次要新節點就先來這裡拿，沒有才 `new`。

要做的功能有：加法、減法、乘法、轉置、輸入 `>>`、輸出 `<<`，還有複製建構子、`operator=`、解構子。

### 解題策略

1. 資料結構怎麼設計：
   - MatrixNode：矩陣的節點，有 `row`、`col`、`value`、`right`、`down`。我直接用 `struct` 把成員都開成 public，這樣不用寫一堆 `friend`，比較單純。
   - Matrix：裡面就一個 `head`（header 節點）和一個 `static` 的 `av`。
   - `right` 鏈：照「列由小到大，同一列再行由小到大」排。
   - `down` 鏈：照「行由小到大，同一行再列由小到大」排。

2. 每個功能怎麼做：
   - 拿節點、還節點（getNode / retNode）：`getNode` 先看 `av` 有沒有現成的，有就拿來用，沒有才 `new`；`retNode` 就是把節點掛回 `av`。`clear` 會把整個矩陣的節點（連 header 也是）一口氣還給 `av`。
   - 新增節點（addNode）：先把新節點接在 `right` 鏈的最後面，再用 `insertDown` 把它插進 `down` 鏈該在的位置。值是 0 的話就不存。
   - 加法、減法（combine）：兩個矩陣的 `right` 鏈都已經排好序了，所以就像把兩個排好序的串列合併，兩個指標一起往前走。位置一樣就把值加起來，位置不一樣就先處理比較前面的那個。減法其實就是「把 B 的值乘 -1 再加」，所以我把加減寫成同一個函式，用 `sign`（1 或 -1）決定是加還是減。
   - 轉置（Transpose）：沿著 `down` 鏈走（也就是一行一行走），每個節點 (r, c) 變成 (c, r) 加進新矩陣。因為原本的「一行一行」剛好就是轉置後的「一列一列」，所以順序不用再整理。
   - 乘法（`operator*`）：結果的第 (i, j) 格，就是 A 的第 i 列跟 B 的第 j 行對應相乘再加起來。A 的第 i 列沿著 `right` 走，B 的第 j 行沿著 `down` 走，兩邊都是由小排到大，A 的行號跟 B 的列號一樣才相乘，做法跟加法的合併很像。

3. 輸入輸出：
   - `operator>>`：先讀列數、行數、非零項數，再讀每一項的（列、行、值）。每讀一項會先檢查位置有沒有超出範圍、順序有沒有照「列、行由小到大」，不對的話就印出警告、跳過那一項。
   - `operator<<`：印成完整的矩陣，有存節點的位置印它的值，沒有存的位置印 0。

---

## 程式實作

以下是這次作業的完整 C++ 程式碼：

```cpp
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
```

---

## 效能分析

### 時間複雜度

先講一下符號：矩陣 $A$ 有 $R_a$ 列、$m$ 個非零項，矩陣 $B$ 有 $C_b$ 行、$n$ 個非零項，$k$ 是運算結果的非零項數。

- **新增節點（`addNode`）：** 接在 `right` 鏈尾端只要一步，但是 `insertDown` 每次都要從 header 開始沿著 `down` 鏈找位置，最糟要把現有的節點全部走過一遍。所以建一個有 $k$ 個節點的矩陣，總共是 **$O(k^2)$**。下面幾個運算的成本大多都是從這裡來的。
- **加法、減法（`combine`）：** 兩個指標把兩條 `right` 鏈走完是 $O(m + n)$，但結果的每個節點都要 `addNode`，所以整體是 **$O((m + n)^2)$**。
- **轉置（`Transpose`）：** 走一遍 `down` 鏈是 $O(m)$，再加上 `addNode` 的成本，整體是 **$O(m^2)$**。
- **乘法（`operator*`）：** 結果有 $R_a \times C_b$ 個格子要算。每一格要先找 B 那一行的起點（最糟 $O(n)$），再做一次合併走訪（最糟 $O(m + n)$），所以是 $O(R_a \cdot C_b \cdot (m + n))$，再加上結果建出來的 $O(k^2)$。
- **輸入（`operator>>`）：** 輸入 $k$ 項，每項都要 `insertDown`，最糟 **$O(k^2)$**。
- **輸出（`operator<<`）：** 每個格子都要印，所以是 **$O(\text{列數} \times \text{行數})$**。
- **複製、解構：** 複製是把每個節點 `addNode` 一遍，**$O(m^2)$**；解構（`clear`）只要走一遍 `right` 鏈，**$O(m)$**。

其實這份程式為了好懂，`down` 鏈每次都從 header 開始找，才會有平方的成本。如果想再快一點，可以像課本那樣，每一行多準備一個 header 節點，新節點就能直接接在那一行的尾巴，不用每次從頭找。

### 空間複雜度

- **節點空間：** 只幫非零項開節點，再加一個 header，所以一個矩陣是 **$O(m)$**。二維陣列是 $O(\text{列數} \times \text{行數})$，越稀疏就省越多。
- **節點重複利用：** 被釋放的節點會掛到 `av`，下次要用直接拿，不用再 `new`。加減乘每次都會做出一個新矩陣、用完又丟掉，這樣同一批節點就會一直被重複使用。
- **代價：** 每個節點除了存值，還多存列號、行號跟兩個指標。如果矩陣其實很滿（大部分都不是 0），用鏈結反而比陣列更浪費。

---

## 測試與驗證

下面每個測試都是我實際跑過的，「預期」是我自己用手算出來的，結果全部一致 ✔。

### 測試一：3×3 基本運算

**想測什麼：** 加、減、乘、轉置最基本的情況。

```
A =                B =
1 0 2              0 5 0
0 3 0              6 0 0
4 0 0              0 0 7
```

```
A + B          A - B            A * B          A 的轉置
1 5 2          1 -5 2           0 5 14         1 0 4
6 3 0          -6 3 0           18 0 0         0 3 0
4 0 7          4 0 -7           0 20 0         2 0 0
```

**結果：** 跟手算的一樣 ✔

### 測試二：不是方陣的乘法

**想測什麼：** A 是 2×3、B 是 3×2，乘出來要變成 2×2，順便測轉置在不是方陣時行列有沒有換對。

```
A =                B =
1 0 2              0 4
0 3 0              5 0
                   6 7
```

```
A * B          A 的轉置       B 的轉置
12 18          1 0            0 5 6
15 0           0 3            4 0 7
               2 0
```

**結果：** 跟手算的一樣 ✔（例如 A * B 的第一列：1×0 + 2×6 = 12、1×4 + 2×7 = 18）

### 測試三：加起來剛好全部消掉

**想測什麼：** 兩個矩陣相加後所有位置都變 0，確認結果沒有留下多餘的 0 節點，也能正常印出來。

```
A =                B =
1 2                -1 -2
0 3                0 -3
```

```
A + B          A - B
0 0            2 4
0 0            0 6
```

**結果：** 跟手算的一樣 ✔

### 測試四：維度對不起來

**想測什麼：** 矩陣大小不合的時候，程式會不會亂算。A 是 2×3、B 是 2×2。

```
選 A + B  →  維度不同，不能做加減！
選 A * B  →  維度不符合，不能相乘！
```

**結果：** 兩種情況都有正確提示，沒有當掉 ✔

### 測試五：全是 0 的矩陣

**想測什麼：** 非零項數是 0 的矩陣（只有 header，沒有其他節點）能不能正常運算。A 是全 0 的 2×2，B 是單位矩陣。

```
A * B          A + B
0 0            1 0
0 0            0 1
```

**結果：** 跟手算的一樣 ✔

### 測試六：亂輸入

**想測什麼：** 輸入順序反過來、或位置超出範圍的時候，程式會不會擋下來。

```
輸入 A：
2 2 3
1 1 5
0 0 1        ← 順序比前一項還前面
9 9 9        ← 超出 2×2 的範圍
```

```
請依照列、行由小到大輸入，忽略這一項！
位置超出範圍，忽略這一項！

顯示 A：
0 0
0 5
```

**結果：** 兩項錯的都被擋下來，A 只留下 (1,1) = 5 ✔

### 測試總整理

| 測試 | 測什麼 | 結果 |
|:---|:---|:---:|
| 一 | 3×3 加、減、乘、轉置 | ✔ |
| 二 | 非方陣的乘法與轉置 | ✔ |
| 三 | 加起來剛好全部消掉 | ✔ |
| 四 | 維度不合的提示 | ✔ |
| 五 | 全 0 矩陣的運算 | ✔ |
| 六 | 輸入順序錯、位置超出範圍 | ✔ |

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

1. **功能都正常：** 加、減、乘、轉置、輸入輸出都算得對。維度不合會提示，不會亂算；結果剛好變 0 的位置也不會留下多餘的節點。
2. **稀疏矩陣的好處：** 只幫非零項開節點，矩陣越稀疏越省空間。再加上 `av` 讓節點重複使用，運算時一直產生又丟掉的暫存矩陣就不用一直 `new`。
3. **還可以再改進：** `down` 鏈每次都從 header 開始找位置，所以建矩陣的成本是平方。如果每一行多一個 header 節點，就能更快。

---

## 申論及開發報告

### 稀疏矩陣實作差異

#### 1. 記憶體管理

- **二維陣列版（Array）：**
  直接開 `int a[列][行]`，寫起來最簡單，要哪個位置直接 `a[i][j]` 就拿到了。但是一個 $1000 \times 1000$ 的矩陣，就算只有幾十個位置不是 0，也要開一百萬格，大部分都是 0，記憶體超浪費。
- **鏈結版（Linked List）：**
  只幫非零項開節點，用多少開多少。缺點是每個節點除了值，還要多存列號、行號跟兩個指標，而且想找某個位置只能一個一個走過去，不能像陣列一樣直接跳到那格。

#### 2. 為什麼要兩條鏈（`right` 和 `down`）

一開始我以為只要 `right` 一條就夠了，後來發現有些功能只靠 `right` 做起來很痛苦：

- **轉置：** 轉置之後的「一列」就是原本的「一行」，所以要沿著 `down` 走，才能照轉置後的順序把節點一個一個加進新矩陣。
- **乘法：** B 的「一行」要拿來跟 A 的「一列」對應相乘，沿著 `down` 走就能直接拿到 B 的第 j 行，不用另外再轉置一次 B。
- **加減法、輸出：** 只用 `right` 就夠了。

所以每個節點會同時在兩條鏈上。`addNode` 先把節點接在 `right` 的尾端，再用 `insertDown` 插進 `down` 鏈。

#### 3. 深層複製

這題最容易出事的又是指標。矩陣的節點都是我們自己 `new` 出來的，如果沒寫 **Copy Constructor**、**Assignment Operator（`operator=`）** 跟 **Destructor**，編譯器預設的淺層複製只會把 `head` 這個指標抄過去而已。結果兩個矩陣抓著同一串節點，其中一個被解構、節點被回收之後，另一個就指到已經被回收的東西，輕則結果亂掉，重則直接當掉。所以這三個一定要一起寫（Rule of Three）。

另外我把「複製內容」獨立寫成 `copyFrom`，讓複製建構子跟 `operator=` 共用，這樣就不用寫兩份一模一樣的程式碼。

#### 4. 輸入檢查

`addNode` 是直接把新節點接在 `right` 鏈的最後面，所以輸入一定要照「列、行由小到大」的順序，不然 `right` 鏈就不是排好的，後面的輸出、加減法都會出問題。為了避免這種情況，我在 `operator>>` 裡加了檢查。比較一下有沒有檢查的差別：

| 比較項目 | 沒有檢查 | 有檢查 |
|:---|:---|:---|
| **測試輸入** | `2 2 2`，`(1,1,5)`、`(0,0,1)`（順序顛倒） | 同左 |
| **程式怎麼處理** | 照輸入順序接在尾端，`right` 鏈變成 (1,1) → (0,0)，不是排好的 | 發現 (0,0) 排在 (1,1) 前面，印出警告並跳過 |
| **顯示 A** | `0 0 / 0 5`（(0,0) 的 1 不見了，使用者完全不知道為什麼） | `0 0 / 0 5`，而且有提示 `請依照列、行由小到大輸入，忽略這一項！` |
| **對後面運算的影響** | 鏈本身已經亂掉，之後的加減法、輸出都可能算錯 | 鏈一定是排好的，結果可靠 |

這個做法是犧牲一點彈性（一定要照順序輸入）來換簡單。如果想要不管什麼順序都能輸入，可以像上次的多項式一樣改成「依位置排序插入」，只是 `right` 鏈也要像 `down` 鏈一樣，用搜尋的方式找位置插入。

#### 5. 心得總結

一開始我覺得稀疏矩陣就是把非零的數字存起來而已，真的動手寫才發現指標比想像中多很多。每個節點要接兩條鏈，其中一條沒接好，輸出就會少東西，或是整個程式卡住。我印象最深的是 `addNode` 一定要照順序呼叫。我測試的時候不小心把輸入順序打反，印出來的矩陣少了一個數字，卻沒有任何錯誤訊息，找了好一陣子才發現是 `right` 鏈沒排好，所以後來才加了輸入檢查。

還有加法跟減法，一開始我寫了兩份幾乎一樣的程式，後來想到減法就是把 B 的值乘 -1，才合成一個 `combine`，程式短了很多，也比較不容易寫錯。乘法則是想通「A 的一列配 B 的一行，其實就是兩條排好序的鏈在合併」，跟加法的概念一樣，這樣就好懂多了。雖然最後效率不是最好（`insertDown` 每次都從頭找），但每個函式在做什麼我都講得出來，測試也全部都過了。
