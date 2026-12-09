# Let's Build a Simple Database

使用 C 語言實作的簡易資料庫引擎，參考 [Let's Build a Simple Database](https://cstack.github.io/db_tutorial/) 教學，從命令列介面、資料序列化與分頁管理，逐步實作以 B-tree 為核心的磁碟儲存結構。

本專案為系統程式設計與資料庫原理的自主學習作品，重點在於理解資料庫底層如何管理記憶體、定位資料、維護索引及保存資料，而非建立完整的 SQL 資料庫管理系統。

## 核心功能

- **互動式命令列（REPL）**：讀取、解析並執行簡化的 `insert`、`select` 指令。
- **資料序列化**：使用 `memcpy()` 與固定欄位偏移量，在結構化資料與二進位儲存格式之間轉換。
- **分頁管理（Pager）**：以 4 KB 為單位管理磁碟資料與記憶體快取，按需載入頁面。
- **B-tree 索引**：以 ID 為鍵值，利用二分搜尋定位資料，支援葉節點、內部節點分裂及根節點重建。
- **Cursor 遍歷**：透過葉節點間的連結依鍵值順序跨頁掃描資料。
- **持久化儲存**：正常執行 `.exit` 時將已載入的頁面寫回磁碟，重新開啟資料庫後可讀取先前儲存的資料。
- **基本錯誤處理**：檢查重複鍵值、負數 ID、欄位長度及必要參數。

## 系統架構

```mermaid
flowchart TD
    A["REPL / 使用者輸入"] --> B["指令解析"]
    B --> C["Statement Executor"]
    B --> M["Meta Commands"]
    C --> D["Table / Cursor"]
    D --> E["B-tree 索引"]
    E --> F["Pager / Page Cache"]
    F --> G["磁碟資料庫檔案"]
    M --> E
    M --> F
```

| 模組 | 主要職責 |
| --- | --- |
| InputBuffer / Statement | 輸入緩衝、指令解析與執行分派 |
| Row | 定義資料欄位及序列化格式 |
| Table / Cursor | 管理根頁面、資料定位與循序遍歷 |
| B-tree | 維護鍵值順序、節點分裂與父子節點關係 |
| Pager | 管理頁面配置、快取及檔案讀寫 |

## 資料與儲存設計

| 欄位 | 型別 | 限制 |
| --- | --- | --- |
| id | uint32_t | 主鍵；目前解析器以 int 讀入 |
| username | char[33] | 最多 32 bytes，不含結尾字元 |
| email | char[256] | 最多 255 bytes，不含結尾字元 |

目前版本的固定儲存參數：

| 項目 | 數值 |
| --- | ---: |
| Page size | 4096 bytes |
| Serialized row size | 293 bytes |
| Leaf node header | 14 bytes |
| Leaf cell size | 297 bytes |
| 每個葉節點最大資料筆數 | 13 |
| 每個內部節點最大鍵值數 | 3（為方便測試分裂而設定） |
| 頁面數上限 | 100 |

### B-tree 設計

內部節點保存子頁面位置與分隔鍵值，葉節點保存完整資料列。當節點容量不足時，透過節點分裂及父節點更新維持樹狀索引；根節點分裂時建立新的樹層級。葉節點另外保存下一個葉節點的頁碼，讓 `select` 可以依 ID 順序掃描。

## 專案結構

```text
.
├── db.c       # 資料庫引擎、REPL、Pager、B-tree 與 Cursor
└── memory.c   # 4 KB 記憶體配置及釋放的獨立練習
```

`memory.c` 透過 `malloc()` 配置五個 4096-byte 記憶體區塊，印出其位址後使用 `free()` 釋放，用於理解動態記憶體配置；它不是資料庫引擎的相依模組。

## 編譯與執行

建議使用 Linux 或 Windows 的 WSL 環境，並安裝 GCC。程式使用 `getline()`、`open()`、`read()`、`write()`、`lseek()` 等 POSIX 介面。

```bash
gcc -std=gnu11 -g -O0 db.c -o db
./db test.db
```

獨立執行記憶體配置練習：

```bash
gcc -g -O0 memory.c -o memory
./memory
```

### 操作範例

```text
db > insert 2 bob bob@example.com
Executed.
db > insert 1 alice alice@example.com
Executed.
db > select
(1, alice, alice@example.com)
(2, bob, bob@example.com)
Executed.
db > insert 1 alice alice@example.com
Error: Duplicate key.
db > .btree
Tree:
- leaf (size 2)
  - 1
  - 2
db > .exit
```

| 指令 | 說明 |
| --- | --- |
| `insert <id> <username> <email>` | 新增資料 |
| `select` | 依 ID 順序列出所有資料 |
| `.btree` | 顯示索引樹結構 |
| `.constants` | 顯示資料列及頁面相關常數 |
| `.exit` | 寫回資料並正常結束 |

## 基本驗證

目前版本已在 Linux / GCC 環境進行基本功能驗證：新增與排序查詢、重複鍵值拒絕、正常關閉後重新開啟，以及 200 筆亂序鍵值插入後重新讀取並核對 ID 順序。這些是功能煙霧測試，不代表已完成完整的正確性或效能測試。

## 學習重點與未來方向

透過此專案練習 C 語言指標操作、動態記憶體管理、二進位資料布局、檔案 I/O、樹狀索引與資料庫儲存引擎設計。

目前僅支援固定欄位的單表資料及簡化指令，尚未提供完整 SQL 語法、條件查詢、更新與刪除、交易管理、崩潰復原、並行存取或快取淘汰機制。後續可強化輸入驗證、頁面容量與 I/O 錯誤處理，並建立自動化測試以驗證不同插入順序及節點分裂情境。

## 參考資料

- [Let's Build a Simple Database — cstack](https://cstack.github.io/db_tutorial/)

本專案為參考上述教學的自主學習實作，並非 SQLite 官方產品或與 SQLite 檔案格式相容的完整資料庫。
