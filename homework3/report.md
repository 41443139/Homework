# 41443139

**作業3**

## 解題說明

本題要求利用物件導向程式設計（OOP）概念，以**環狀鏈結串列（Circular Linked List）**實作一個能處理單變數多項式的類別 Polynomial。多項式的每個非零項存成一個節點，並設置一個 header 節點，搭配**可用空間串列（Available Space List, `av`）**回收與重複利用節點，實作多項式加法、減法、乘法、代入數值求值，以及輸入／輸出運算子重載等完整操作。

### 解題策略

1. 資料結構設計：
   - Term 結構：儲存單項的係數（coef）與次方（exp）。
   - ChainNode 類別：鏈結節點，包含資料 `data` 與指向下一個節點的 `link`。
   - ChainIterator 類別：迭代器，提供 `*`、`->`、`++`、`==`、`!=`，用來走訪串列。
   - Polynomial 類別：內部有一個 header 節點（`coef = 0`、`exp = -1`），最後一個節點的 `link` 指回 header，形成環狀。項目依次方由大到小（降冪）排列。
   - 可用空間串列：以 `static` 成員 `av` 管理被釋放的節點，要節點時先從 `av` 拿，沒有才 `new`。

2. 核心運算方法：
   - 取得與回收節點 (GetNode / RetChain)：`GetNode` 優先使用 `av` 的節點；`RetChain` 把整條環狀串列接到 `av` 的前面，達到節點重複利用。
   - 尾端新增 (Attach)：在串列尾端接上新項，係數為 0 的項直接略過，用於加減乘的結果建立。
   - 排序插入 (InsertTerm)：用於輸入。依次方由大到小找到插入位置；若遇到同次項則累加係數，累加後為 0 就把該節點移除並還給 `av`。
   - 多項式加法 (`operator+`)：雙指標法（Two Pointers）同步走訪兩個串列，同次項相加、不同次項則先取次方較大的那項，時間效率為線性。
   - 多項式減法 (`operator-`)：與加法相同，但第二個多項式的項要變號。
   - 多項式乘法 (`operator*`)：A 的每一項乘上整個 B 得到暫存多項式，再用加法逐一累加到結果中。
   - 代入求值 (Evaluate)：走訪所有非零項，呼叫 `pow(x, exp)` 計算各項數值並累加。

3. I/O 運算子多載：
   - 重載 `operator>>`：先讀取項數 $n$，再依序讀入每一項的係數與次方，使用 `InsertTerm` 自動排序並合併同次項，所以輸入順序不用管。
   - 重載 `operator<<`：格式化輸出成數學式，處理正負號連接、省略係數 1、常數項與一次項的美化呈現。

---

## 程式實作

以下為此次作業的完整 C++ 程式碼：

```cpp
#include <iostream>
#include <cmath>
using namespace std;

// 多項式的一個項:係數 + 次方
struct Term {
    int coef;
    int exp;
};

// 鏈結節點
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

// 迭代器,用來走訪鏈結
template <class T>
class ChainIterator {
private:
    ChainNode<T>* current;
public:
    ChainIterator(ChainNode<T>* p = 0) { current = p; }

    T& operator*() const { return current->data; }
    T* operator->() const { return &(current->data); }

    // 前置 ++
    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }
    // 後置 ++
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
    ChainNode<Term>* header;        // 環狀鏈結的 header node
    static ChainNode<Term>* av;     // 可用空間串列 (available space list)

    // 取得一個節點:av 有的話先拿 av 的,沒有才 new
    ChainNode<Term>* GetNode() {
        ChainNode<Term>* x;
        if (av != 0) {
            x = av;
            av = av->link;
        } else {
            x = new ChainNode<Term>;
        }
        return x;
    }

    // 建立 header node
    void InitHeader() {
        header = GetNode();
        header->data.coef = 0;
        header->data.exp = -1;
        header->link = header;      // 指向自己,形成環
    }

    // 把整條環狀鏈結還給 av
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

    // 在 last 後面接一個新項,係數是 0 就不用接
    void Attach(ChainNode<Term>*& last, int c, int e) {
        if (c == 0) return;
        ChainNode<Term>* p = GetNode();
        p->data.coef = c;
        p->data.exp = e;
        p->link = header;           // 新節點接回 header
        last->link = p;
        last = p;
    }

    // 依指數由大到小,把一項插進正確的位置
    // 如果已經有相同指數,就把係數加起來
    void InsertTerm(int c, int e) {
        if (c == 0) return;

        ChainNode<Term>* prev = header;
        ChainNode<Term>* cur = header->link;

        // 找到第一個指數 <= e 的位置
        while (cur != header && cur->data.exp > e) {
            prev = cur;
            cur = cur->link;
        }

        if (cur != header && cur->data.exp == e) {
            // 指數相同,係數相加
            cur->data.coef += c;
            if (cur->data.coef == 0) {
                // 加完變 0,把這個節點移除並還給 av
                prev->link = cur->link;
                cur->link = av;
                av = cur;
            }
        } else {
            // 沒有相同指數,插在 prev 和 cur 中間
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

    // 建構子
    Polynomial() {
        InitHeader();
    }

    // 複製建構子
    Polynomial(const Polynomial<T>& a) {
        InitHeader();
        ChainNode<Term>* last = header;
        for (iterator it = a.Begin(); it != a.End(); ++it)
            Attach(last, it->coef, it->exp);
    }

    // 指定運算子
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

    // 解構子
    ~Polynomial() {
        RetChain();
    }

    // 加法
    Polynomial<T> operator+(const Polynomial<T>& b) const {
        Polynomial<T> c;
        ChainNode<Term>* last = c.header;
        iterator pa = Begin();
        iterator pb = b.Begin();

        while (pa != End() && pb != b.End()) {
            if (pa->exp == pb->exp) {
                int sum = pa->coef + pb->coef;
                c.Attach(last, sum, pa->exp);   // sum 為 0 時 Attach 會自己跳過
                ++pa;
                ++pb;
            } else if (pa->exp > pb->exp) {
                c.Attach(last, pa->coef, pa->exp);
                ++pa;
            } else {
                c.Attach(last, pb->coef, pb->exp);
                ++pb;
            }
        }
        // 把剩下的接上去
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

    // 減法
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
            } else if (pa->exp > pb->exp) {
                c.Attach(last, pa->coef, pa->exp);
                ++pa;
            } else {
                c.Attach(last, -(pb->coef), pb->exp);   // b 的項要變號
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

    // 乘法:A 的每一項乘上整個 B,再一個一個加起來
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

    // 代入 x 求值
    float Evaluate(float x) const {
        float sum = 0;
        for (iterator it = Begin(); it != End(); ++it) {
            sum = sum + it->coef * pow(x, it->exp);
        }
        return sum;
    }

    // 輸入:先輸入項數 n,再輸入 n 組 (係數 次方)
    // 不用管輸入順序,會自動排成由大到小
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

    // 輸出:印成數學式,例如 3x^8 + 4x^6 - x^2 + 5
    friend ostream& operator<<(ostream& os, const Polynomial<T>& x) {
        // 沒有任何項就是 0
        if (x.Begin() == x.End()) {
            os << "0";
            return os;
        }

        bool first = true;   // 判斷是不是第一項(第一項前面不用印 + )
        for (iterator it = x.Begin(); it != x.End(); ++it) {
            int c = it->coef;
            int e = it->exp;

            // 先處理正負號
            if (first) {
                if (c < 0) os << "-";
            } else {
                if (c < 0) os << " - ";
                else os << " + ";
            }

            // 係數取絕對值
            int absC = c;
            if (c < 0) absC = -c;

            // 常數項 (e == 0) 一定要印係數
            // 其他項係數是 1 的話就省略,只印 x
            if (e == 0) {
                os << absC;
            } else {
                if (absC != 1) os << absC;
                os << "x";
                if (e != 1) os << "^" << e;
            }

            first = false;
        }
        return os;
    }
};

// static 成員要在外面初始化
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
```

---

## 效能分析

### 時間複雜度

設多項式 $A$ 包含 $m$ 個非零項，多項式 $B$ 包含 $n$ 個非零項：

- **加法運算 (`operator+`)：** 採用雙指標同步走訪兩個串列，迴圈次數最多為 $m + n$ 次。每次 `Attach` 都是直接接在尾端的指標，為常數時間，故時間複雜度為 **$O(m + n)$**。
- **減法運算 (`operator-`)：** 與加法相同，時間複雜度為 **$O(m + n)$**。
- **乘法運算 (`operator*`)：** A 的每一項要產生長度為 $n$ 的暫存多項式，再與目前的結果相加。第 $i$ 次相加時，結果最多有 $i \cdot n$ 項，加法與指定運算（複製）都要走訪這麼多節點，所以總共是 $\sum_{i=1}^{m} i \cdot n$，最壞時間複雜度為 **$O(m^2 \cdot n)$**。
- **輸入 (`operator>>`)：** 每讀一項就呼叫一次 `InsertTerm`，最壞要走訪整條串列，輸入 $k$ 項為 **$O(k^2)$**；如果輸入本來就是降冪排列，每次只需要走到尾端，仍是 $O(k^2)$ 的上限，但實際上很快。
- **代入求值 (`Evaluate`)：** 走訪串列各項並計算乘冪，時間複雜度為 **$O(m)$**。
- **節點回收 (`RetChain`)：** 因為要先走到最後一個節點才能把串列接到 `av`，所以是 **$O(m)$**。

### 空間複雜度

- **動態儲存空間：** 只為係數不為 0 的項配置節點，加上一個 header 節點，空間複雜度為 **$O(m + n)$**。
- **節點重複利用：** 釋放的節點不會立刻 `delete`，而是掛到 `av`，下次需要時直接取用，減少頻繁 `new` 的次數（乘法會一直建立、丟棄暫存多項式，效果特別明顯）。
- **相較於陣列版本：** 鏈結版本不需要在容量不足時整塊複製（倍增擴充），但每個節點要多存一個指標，且走訪時記憶體不連續，是以額外空間換取彈性的做法。

---

## 測試與驗證

### 測試案例

| 測試案例 | 多項式 $P_1(x)$ | 多項式 $P_2(x)$ | 測試功能 | 預期輸出 | 實際輸出 |
|:---|:---|:---|:---|:---|:---|
| **測試一** | $3x^2 + 2x + 1$ | $2x^2 - 2x + 5$ | 加、減、乘、求值 ($x=2$) | 加：$5x^2 + 6$<br>減：$x^2 + 4x - 4$<br>乘：$6x^4 - 2x^3 + 13x^2 + 8x + 5$<br>求值：$12 + 4 + 1 = 17$ | `5x^2 + 6`<br>`x^2 + 4x - 4`<br>`6x^4 - 2x^3 + 13x^2 + 8x + 5`<br>`17` |
| **測試二** | $x + 1$ | $x - 1$ | 相加、相減、相乘 | 加：$2x$<br>減：$2$<br>乘：$x^2 - 1$ | `2x`<br>`2`<br>`x^2 - 1` |
| **測試三** | $x^6$ 與 $x^2$ 由小到大輸入：$2x^6 + x^2$ | $3x^8 + 2x^6$ | 輸入順序顛倒、同次項合併 | 加：$3x^8 + 4x^6 + x^2$<br>減：$-3x^8 + x^2$<br>乘：$6x^{14} + 4x^{12} + 3x^{10} + 2x^8$<br>求值：$128 + 4 = 132$ | `3x^8 + 4x^6 + x^2`<br>`-3x^8 + x^2`<br>`6x^14 + 4x^12 + 3x^10 + 2x^8`<br>`132` |
| **測試四** | $4x^4 - 2x^2$ | $-4x^4 + 2x^2$ | 完全相消 | 加：$0$<br>減：$8x^4 - 4x^2$ | `0`<br>`8x^4 - 4x^2` |
| **測試五** | 輸入 $2x^2,\ 3x^2,\ 1$（同次項重複輸入） | $2x^3,\ -2x^3$（輸入後相消） | 輸入時合併、輸入後變 0 | $P_1 = 5x^2 + 1$<br>$P_2 = 0$ | `5x^2 + 1`<br>`0` |

### 編譯與執行指令

```shell
$ g++ -std=c++17 -o polynomial homework3.cpp
$ ./polynomial
請輸入多項式 P1 (格式: 項數 n c1 e1 c2 e2 ...): 2 1 2 2 6
請輸入多項式 P2 (格式: 項數 n c1 e1 c2 e2 ...): 2 2 6 3 8

P1 = 2x^6 + x^2
P2 = 3x^8 + 2x^6
P1 + P2 = 3x^8 + 4x^6 + x^2
P1 - P2 = -3x^8 + x^2
P1 * P2 = 6x^14 + 4x^12 + 3x^10 + 2x^8
P1(2) = 132
```

## 結論

1. **功能完整且運算正確：** 程式能正確完成多項式的輸入解析、降冪整理、同類項合併、加減乘運算與求值，並能將係數為 0 的項目消去，結果以一般數學式的格式輸出。
2. **鏈結串列與節點回收：** 使用環狀鏈結串列加上 header 節點，空多項式也不需要特別判斷；搭配可用空間串列 `av` 讓節點重複利用，減少記憶體配置的次數。

---

## 申論及開發報告

### 多項式物件導向實作差異

#### 1. 記憶體管理

- **陣列版本（Array of Terms）：**
  用 `Term*` 動態陣列存非零項，容量不夠要自己擴充，擴充時得把整個陣列複製到新位置。刪除中間某一項時，後面的項目都要往前移。
- **環狀鏈結版本（Circular Linked List）：**
  每一項是一個節點，新增或刪除只要改指標，不用搬動其他項目。這次再加上 header 節點與 `av` 可用空間串列，節點用完不是還給系統，而是留著下次再用，在乘法這種會一直建立暫存多項式的運算裡特別有用。

#### 2. 深層複製

我覺得這題最危險的大坑就是指標。因為類別裡面的節點是自己用 `new` 抓出來的，如果沒有寫 **Copy Constructor**、**Assignment Operator (`operator=`)** 和 **Destructor**，編譯器預設的淺層複製只會把 `header` 指標抄一份。
結果兩個多項式同時抓著同一條串列，其中一個被解構後，另一個就變成指向已經回收的節點，程式很容易直接當掉。所以這三個函式一定要一起寫（Rule of Three），複製時是把每個節點重新 `Attach` 一遍，不是只複製指標。

#### 3. 輸出格式化

- **正負號不要打架：** 第一項如果是負的就印 `-`，後面的項目正的接 ` + `、負的接 ` - `，並且把係數取絕對值，才不會印出 `+ -3x` 這種結果。
- **係數是 1：** 次方大於 0 的項，如果係數剛好是 1，就把 1 省略，只印 `x^2`。
- **次方是 0 跟 1：** 一次方不印 `^1`，常數項（次方是 0）則只印數字、不印 `x`。
- **剛好抵銷：** 兩個式子相減全部消光時，串列裡只剩 header，這時要單獨印 `0`，不然螢幕會一片空白。

#### 4. 輸入順序處理

- **程式碼實作差異：**
  - **未排序版本（只用 Attach 接在尾端）：**
    輸入的項目直接接到串列尾端，不管次方大小。
    ```cpp
    ChainNode<Term>* last = x.header;
    for (int i = 0; i < n; i++) {
        int c, e;
        is >> c >> e;
        x.Attach(last, c, e);
    }
    ```
  - **有排序版本（InsertTerm）：**
    每讀一項就從 header 開始找位置，次方由大到小，遇到相同次方就合併係數。
    ```cpp
    for (int i = 0; i < n; i++) {
        int c, e;
        is >> c >> e;
        x.InsertTerm(c, e);
    }
    ```

- **執行結果與影響比較：**

| 比較項目 | 未排序版本（Attach） | 有排序版本（InsertTerm） |
|:---|:---|:---|
| **測試輸入** | P1：`2 1 2 2 6`（次方由小到大）<br>P2：`2 2 6 3 8` | P1：`2 1 2 2 6`<br>P2：`2 2 6 3 8` |
| **P1 + P2 結果** | `2x^6 + 3x^8 + x^2 + 2x^6`（四項，沒有合併） | `3x^8 + 4x^6 + x^2` |
| **對加減法影響** | **運算錯誤**。雙指標演算法假設兩個多項式都是降冪，沒排序就無法對齊同次項。 | **運算正確**。雙指標以 $O(m+n)$ 線性走訪並正確合併。 |
| **對乘法影響** | 乘法靠加法累加，結果同樣不對。 | 結果正確且已排序。 |
| **輸入成本** | $O(k)$ | $O(k^2)$（換來正確性與容錯） |

#### 5. 心得總結

一開始我以為只要把輸入的項目一個一個接在串列後面就好，結果測試的時候隨手輸入了由小到大的次方，加法跟減法的結果就全部亂掉，同次方的項目也沒有合併，一度以為是加法寫錯。後來才發現是雙指標的做法本來就假設兩邊都是降冪，問題出在輸入。所以我另外寫了 `InsertTerm`，讓輸入時就自動排序、合併，之後的運算就不用擔心順序。

另外環狀鏈結加上 header 節點跟 `av` 回收，一開始看得很頭痛，尤其是 `RetChain` 要把整條環接到 `av` 前面，一不小心就會斷鏈。但寫完之後覺得 header 節點讓空串列跟一般串列的處理方式一致，真的省掉很多特判。最後所有加、減、乘、求值跟輸出格式都測試成功，也算是對指標跟動態記憶體多了一些實際的體會。
