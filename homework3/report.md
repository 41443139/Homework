# 41443139

**作業3**

## 解題說明

這題要我們用**環狀鏈結串列（Circular Linked List）**來寫一個多項式類別 Polynomial。每一個非零項放在一個節點裡，最前面放一個 header 節點，最後一個節點再接回 header，繞成一個圈。節點用完不是直接丟掉，而是丟進**可用空間串列（`av`）**，之後要新節點就先從這裡拿，沒有才 `new`。功能有加、減、乘、代入 x 求值，還有輸入 `>>`、輸出 `<<` 的運算子重載。

### 解題策略

1. 資料結構怎麼設計：
   - Term：一個項，放係數（coef）跟次方（exp）。
   - ChainNode：鏈結節點，放資料 `data` 跟指向下一個節點的 `link`。
   - ChainIterator：迭代器，有 `*`、`->`、`++`、`==`、`!=`，拿來一個一個走訪串列。
   - Polynomial：裡面有一個 header 節點（`coef = 0`、`exp = -1`），最後一個節點的 `link` 指回 header。項目都照次方由大到小（降冪）排好。
   - `av`：`static` 成員，專門放被回收的節點。

2. 核心運算怎麼做：
   - 拿節點跟還節點（GetNode / RetChain）：`GetNode` 先看 `av` 有沒有現成的，有就拿，沒有才 `new`。`RetChain` 是把整條串列一口氣接到 `av` 前面。
   - 接在尾端（Attach）：直接把新項接在最後面，係數是 0 就跳過。加減乘算出來的結果都是用它建出來的。
   - 排序插入（InsertTerm）：輸入的時候用。從頭找到對的位置（次方由大到小），如果遇到一樣的次方就把係數加起來，加完剛好變 0 就把那個節點拔掉還給 `av`。
   - 加法（`operator+`）：兩個指標各走一條串列，次方一樣就係數相加，不一樣就先取次方大的那個，走一遍就好。
   - 減法（`operator-`）：跟加法差不多，只是第二個多項式的項要先變號。
   - 乘法（`operator*`）：A 的每一項去乘整個 B，得到一個暫存多項式，再用加法加到結果裡。
   - 代入求值（Evaluate）：每一項都用 `pow(x, exp)` 算出來再加總。

3. 輸入輸出運算子：
   - `operator>>`：先讀項數 $n$，再讀 $n$ 組（係數、次方），每讀一項就丟進 `InsertTerm`，所以不管怎麼亂輸都會自動排好、同次方也會自動合併。
   - `operator<<`：輸出成一般數學式，正負號、係數 1、常數項、一次項都有處理，不會印出怪怪的東西。

---

## 程式實作

以下是這次作業的完整 C++ 程式碼：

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

設多項式 $A$ 有 $m$ 個非零項，多項式 $B$ 有 $n$ 個非零項：

- **加法（`operator+`）：** 兩個指標各走一條串列，最多走 $m + n$ 次。每次 `Attach` 都是直接接在尾巴，一步就好，所以是 **$O(m + n)$**。
- **減法（`operator-`）：** 跟加法一樣，**$O(m + n)$**。
- **乘法（`operator*`）：** A 的每一項都要先做出一個 $n$ 項的暫存多項式，再跟目前的結果相加。做到第 $i$ 項時，結果最多有 $i \cdot n$ 項，相加加上指定（複製）都要把這麼多節點走過一遍，全部加起來是 $\sum_{i=1}^{m} i \cdot n$，最壞情況是 **$O(m^2 \cdot n)$**。
- **輸入（`operator>>`）：** 每讀一項就呼叫一次 `InsertTerm`，每次最差要把整條串列走完，輸入 $k$ 項大概是 **$O(k^2)$**。
- **代入求值（`Evaluate`）：** 每一項算一次乘冪，**$O(m)$**。
- **回收節點（`RetChain`）：** 要先走到最後一個節點才能接到 `av`，所以是 **$O(m)$**。

### 空間複雜度

- **動態空間：** 只幫係數不是 0 的項開節點，再加一個 header，所以是 **$O(m + n)$**。
- **節點重複利用：** 釋放的節點不會馬上 `delete`，而是掛到 `av`，下次直接拿來用，少做很多次 `new`。乘法會一直建暫存多項式又丟掉，這招特別有用。
- **跟陣列版比：** 鏈結版不用像陣列那樣容量滿了就整塊搬家，但每個節點多一個指標，而且記憶體不是連續的，算是用多一點空間換比較有彈性。

---

## 測試與驗證

### 測試案例

| 測試案例 | 多項式 $P_1(x)$ | 多項式 $P_2(x)$ | 測試功能 | 預期輸出 | 實際輸出 |
|:---|:---|:---|:---|:---|:---|
| **測試一** | $3x^2 + 2x + 1$ | $2x^2 - 2x + 5$ | 加、減、乘、求值 ($x=2$) | 加：$5x^2 + 6$<br>減：$x^2 + 4x - 4$<br>乘：$6x^4 - 2x^3 + 13x^2 + 8x + 5$<br>求值：$12 + 4 + 1 = 17$ | `5x^2 + 6`<br>`x^2 + 4x - 4`<br>`6x^4 - 2x^3 + 13x^2 + 8x + 5`<br>`17` |
| **測試二** | $x + 1$ | $x - 1$ | 相加、相減、相乘 | 加：$2x$<br>減：$2$<br>乘：$x^2 - 1$ | `2x`<br>`2`<br>`x^2 - 1` |
| **測試三** | $2x^6 + x^2$（故意由小到大輸入） | $3x^8 + 2x^6$ | 輸入順序顛倒、同次項合併 | 加：$3x^8 + 4x^6 + x^2$<br>減：$-3x^8 + x^2$<br>乘：$6x^{14} + 4x^{12} + 3x^{10} + 2x^8$<br>求值：$128 + 4 = 132$ | `3x^8 + 4x^6 + x^2`<br>`-3x^8 + x^2`<br>`6x^14 + 4x^12 + 3x^10 + 2x^8`<br>`132` |
| **測試四** | $4x^4 - 2x^2$ | $-4x^4 + 2x^2$ | 完全消掉 | 加：$0$<br>減：$8x^4 - 4x^2$ | `0`<br>`8x^4 - 4x^2` |
| **測試五** | 輸入 $2x^2,\ 3x^2,\ 1$（同次方輸入兩次） | $2x^3,\ -2x^3$（輸入完剛好消掉） | 輸入時合併、輸入後變 0 | $P_1 = 5x^2 + 1$<br>$P_2 = 0$ | `5x^2 + 1`<br>`0` |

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

1. **功能都能正常跑：** 輸入、排序、合併同次項、加減乘、求值都算得對，係數變 0 的項也會被拿掉，輸出也是一般數學式的樣子。
2. **鏈結串列加節點回收：** 用環狀串列加 header 節點，空的多項式也不用另外判斷；再配上 `av` 讓節點重複使用，少了很多 `new`。

---

## 申論及開發報告

### 多項式物件導向實作差異

#### 1. 記憶體管理

- **陣列版（Array of Terms）：**
  用 `Term*` 動態陣列存非零項，容量不夠就要自己擴充，而且擴充時要把整個陣列複製到新的地方。要刪掉中間某一項的話，後面的項目還得全部往前移，有點麻煩。
- **環狀鏈結版（Circular Linked List）：**
  一個項就是一個節點，新增或刪除只要改指標，不用搬其他項目。這次還多加了 header 節點跟 `av`，節點用完不還給系統而是留著下次用，像乘法這種一直建暫存多項式的運算就很划算。

#### 2. 深層複製

我覺得這題最大的坑就是指標。類別裡的節點都是自己 `new` 出來的，如果沒寫 **Copy Constructor**、**Assignment Operator（`operator=`）** 跟 **Destructor**，編譯器預設的淺層複製只會把 `header` 這個指標抄過去而已。
結果兩個多項式抓著同一條串列，其中一個被解構、節點被回收之後，另一個就變成指著已經被回收的節點，程式很容易直接當掉。所以這三個一定要一起寫（Rule of Three），複製的時候是把每個節點重新 `Attach` 一遍，不是只抄指標。

#### 3. 輸出格式化

- **正負號別打架：** 第一項是負的就印 `-`，後面的項正的接 ` + `、負的接 ` - `，而且係數要先取絕對值，不然會印出 `+ -3x` 這種很醜的東西。
- **係數是 1：** 次方大於 0 的時候，係數剛好是 1 就不要印 1，只印 `x^2`。
- **次方是 0 跟 1：** 一次方不能印 `^1`，常數項（次方 0）只印數字、不能有 `x`。
- **剛好消光：** 兩個式子相減全部消掉時，串列裡只剩 header，這時候要印一個 `0`，不然畫面會一片空白，會以為程式壞了。

#### 4. 輸入順序處理

- **程式碼差異：**
  - **沒排序的版本（只用 Attach 接在尾巴）：**
    輸入的項目不管次方大小，直接接在串列最後面。
    ```cpp
    ChainNode<Term>* last = x.header;
    for (int i = 0; i < n; i++) {
        int c, e;
        is >> c >> e;
        x.Attach(last, c, e);
    }
    ```
  - **有排序的版本（InsertTerm）：**
    每讀一項就從 header 開始找位置，次方由大到小，遇到一樣的次方就把係數加起來。
    ```cpp
    for (int i = 0; i < n; i++) {
        int c, e;
        is >> c >> e;
        x.InsertTerm(c, e);
    }
    ```

- **執行結果比較：**

| 比較項目 | 沒排序（Attach） | 有排序（InsertTerm） |
|:---|:---|:---|
| **測試輸入** | P1：`2 1 2 2 6`（次方由小到大）<br>P2：`2 2 6 3 8` | P1：`2 1 2 2 6`<br>P2：`2 2 6 3 8` |
| **P1 + P2 結果** | `2x^6 + 3x^8 + x^2 + 2x^6`（四項，完全沒合併） | `3x^8 + 4x^6 + x^2` |
| **對加減法的影響** | **算錯**。雙指標的做法本來就假設兩邊都是降冪，沒排序就對不到同次方的項。 | **算對**。雙指標一路走下去就能正確合併。 |
| **對乘法的影響** | 乘法是靠加法累加的，所以也跟著錯。 | 結果正確，而且已經排好。 |
| **輸入的成本** | $O(k)$ | $O(k^2)$（多花一點時間，換來正確） |

#### 5. 心得總結

一開始我想得很簡單，覺得輸入的項目一個一個接在串列後面就好。結果測試的時候隨便輸入了次方由小到大的多項式，加法跟減法的結果直接全部亂掉，同次方的項也沒有合併，我還一度以為是加法寫錯，檢查了好久。後來才發現是雙指標本來就假設兩邊都是降冪，問題其實出在輸入。所以我另外寫了 `InsertTerm`，讓輸入的時候就先排好、順便合併，後面的運算就不用再擔心順序了。

另外環狀鏈結加 header 節點再加上 `av` 回收，一開始看得頭很痛，尤其是 `RetChain` 要把整圈接到 `av` 前面，一個不小心就會斷鏈。不過寫完之後覺得 header 節點真的很方便，空的跟不空的串列可以用同一套寫法，省掉很多特判。最後加、減、乘、求值跟輸出都測試成功，對指標跟動態記憶體也比較有感覺了。
