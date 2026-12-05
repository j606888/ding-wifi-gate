# ding-wifi-gate

用 LINE Bot 控制家裡鐵捲門的 IoT 專案。

## 背景

原本裝了「捲門衛士」Wi-Fi 開關（已倒閉，遙控器買不到、帳號額度只有 3 個）。目標是自製替代品，透過 LINE 控制鐵捲門，可開放給任意人數使用。

## 硬體

- **鐵捲門控制器**：3S 品牌白色盒子，接在馬達旁
- **捲門衛士**：並聯在 3S 控制器上的 Wi-Fi 外掛模組，接出 4 條線（紅、白、黑、綠/黃），對應上/下/停/COM 乾接點訊號
- **ESP32**：NodeMCU 開發板，CP2102 晶片，用 Micro-USB 連接 Mac
- **繼電器模組**：HW-316，4路 5V，JQC3F-05VDC-C 繼電器，黃色 Jumper 保持接著

## 系統架構

```
用戶 LINE
  ↓ Webhook
Vercel (Next.js)  https://ding-wifi-gate.vercel.app
  ↓ 查/寫 Supabase（用戶權限、操作紀錄）
Supabase (PostgreSQL)
  ↓ MQTT Publish
HiveMQ Cloud (免費 Serverless Cluster)
  ↓ MQTT Push
ESP32（家裡，長連線訂閱 home/garage topic）
  ↓ GPIO 26/27/14
繼電器模組（HW-316）
  ↓ 乾接點 NO+COM
鐵捲門控制器（3S）端子台
```

## 完成進度

- [x] ESP32 燒錄韌體，連上 Wi-Fi
- [x] ESP32 訂閱 HiveMQ MQTT（`home/garage` topic）
- [x] Next.js LINE Webhook `POST /api/webhook`（驗證簽名、解析指令、發 MQTT、回覆用戶）
- [x] LINE Bot 傳「開門/關門/停」→ ESP32 LED 閃動（全鏈路驗證成功）
- [x] 部署 Vercel（`https://ding-wifi-gate.vercel.app/api/webhook`），LINE Webhook 驗證成功
- [x] 接繼電器模組，LINE 實際控制鐵捲門成功（全鏈路驗證）
- [x] Supabase 整合：用戶管理（`users` 表）＋操作紀錄（`access_logs` 表）
- [x] 權限管理：新用戶自動建立帳號，管理員手動開通 `is_active`
- [x] LINE Rich Menu：快速開門/關門/停止按鈕
- [x] 「誰來了」指令：顯示最新 5 筆開門紀錄（相對時間格式）
- [x] 加入主畫面（不上 App Store）：manifest＋圖示、iOS 上後台控制頁提示「加到主畫面」＋教學、safe area、切回來自動重抓
- [x] 密碼網頁開門：訪客在 `/` 輸入 6 位數密碼開門、顯示關門按鈕；管理員後台 `/admin` 設定密碼（標籤＋可用時間區間）並看使用次數。紀錄整合進「誰來了」＋ Bark 推播
- [x] Apple Watch 捷徑開門／關門：`POST /api/watch/open`、`/api/watch/close`（Bearer token，10 秒冷卻，回一行純文字）

## 待辦事項

1. **線路整理**
   - 目前裸線外露，需裝入盒子保護
   - 規劃：找適合的塑膠盒，固定 ESP32 + 繼電器模組，線路整齊收納

2. **App 帳號部署**：SQL（第 6、7 段）、Vercel 環境變數（`DATABASE_URL`、`BETTER_AUTH_*`、`APPLE_*`）都已設定（2026-10-22），剩合併 `feature/accounts` 部署。Apple 網頁登入只有正式站能走完（Return URL 只登記正式網域）

3. **密碼網頁開門部署**
   - 在 Supabase SQL Editor 執行 `scripts/schema.sql`
   - Vercel 環境變數加上 `ADMIN_PASSWORD`、`APP_SECRET`

## 關鍵設定

| 項目 | 值 |
|------|----|
| MQTT Host | `ae9640ca2d934e45945aeaca2fc6d8e1.s1.eu.hivemq.cloud` |
| MQTT Port | `8883` (TLS) |
| MQTT Topic | `home/garage` |
| MQTT Username | `j606888` |
| LINE Channel ID | `2010306542` |
| ESP32 Wi-Fi SSID | `james` |
| Supabase URL | `SUPABASE_URL` in `.env.local` |
| Apple Team ID | `MU75KPDK26` |
| iOS Bundle ID | `com.wifigate.app`（App ID「WiFi Gate」，Sign in with Apple primary） |
| Apple Services ID | `com.wifigate.web`（網頁 Apple 登入；Return URL `https://ding-wifi-gate.vercel.app/api/auth/callback/apple`） |
| Apple Key ID | `BDNA53MGXA`（Sign in with Apple；`.p8` 只能下載一次，自己備份） |

完整密碼在 `.env.local`（不進 git）；韌體的 Wi-Fi／MQTT 帳密在 `firmware/main/secrets.h`（不進 git）。
韌體和後端都會驗證 MQTT 伺服器憑證；韌體的根憑證寫在 `secrets.h`，換 broker 要一起換。
裝置和後端（Vercel）用不同的 MQTT 帳號。

需要的環境變數：
- `LINE_CHANNEL_SECRET`
- `LINE_CHANNEL_ACCESS_TOKEN`
- `MQTT_HOST` / `MQTT_PORT` / `MQTT_USERNAME` / `MQTT_PASSWORD`（topic 改存在 `gates.mqtt_topic`，`MQTT_TOPIC` 已不使用）
- `SUPABASE_URL`
- `SUPABASE_SERVICE_ROLE_KEY`
- `ADMIN_PASSWORD`（後台 `/admin` 登入密碼）
- `APP_SECRET`（HMAC 簽章密鑰，用於管理員 cookie ＋ 關門 token）
- `BARK_KEYS`（Bark iOS 推播 Key，門被操作時發推播；可用逗號分隔多人，例如 `key1,key2`）
- `BARK_SERVER`（選填，自架 Bark 伺服器；預設 `https://api.day.app`）
- `MQTT_DRY_RUN`（選填，設 `1`/`true` 時只印 log 不真的發 MQTT，本機測試開/關門流程用，鐵門不會動）
- `LINE_RICH_MENU_BOUND_ID`（「已綁定」Rich Menu 的 ID，`scripts/setup_rich_menu.sh` 跑完會印出；沒設時開通不會換選單）
- `DATABASE_URL`（Supabase pooler transaction mode，port 6543；Better Auth 直連 Postgres 用）
- `BETTER_AUTH_SECRET`（App 帳號 session 簽章）/ `BETTER_AUTH_URL`（正式站網址）
- `APPLE_CLIENT_ID`（Services ID）/ `APPLE_TEAM_ID` / `APPLE_KEY_ID` / `APPLE_PRIVATE_KEY`（換行存成 `\n`）/ `APPLE_APP_BUNDLE_IDENTIFIER`：Sign in with Apple，沒設就只有 Email 登入
- `WATCH_SHORTCUT_OPEN_URL` / `WATCH_SHORTCUT_CLOSE_URL`（選填，手錶捷徑範本的 iCloud 分享連結，後台「手錶」分享訊息會附上；沒設就附手動設定步驟）
- `LINE_ADD_FRIEND_URL`（選填，LINE 加好友連結，放進啟動碼的分享訊息）

## 檔案結構

```
ding-wifi-gate/
├── firmware/
│   └── main/
│       ├── main.ino       # ESP32 韌體：連 Wi-Fi + 訂閱 MQTT + 繼電器控制
│       ├── secrets.example.h # 設定範本；複製成 secrets.h 填 Wi-Fi、MQTT 帳密、根憑證
│       └── secrets.h      # 真正的帳密（不進 git）
├── app/
│   ├── page.tsx           # 公開密碼開門頁（輸入密碼→開門→關門按鈕）
│   ├── manifest.ts        # 加入主畫面用（沒設 start_url：從哪頁加就從哪頁開）
│   ├── components/
│   │   ├── GarageScene.tsx# 鐵捲門插畫＋動畫（5 秒捲上/下，門開 3 秒後小偷探頭）
│   │   └── icons.tsx      # 線條圖示
│   ├── admin/
│   │   ├── page.tsx       # 後台（server component，驗 cookie）
│   │   ├── AdminClient.tsx# 後台外框：手機底部導覽 控制 / 紀錄 / 管理；電腦版（lg 以上）左側選單
│   │   ├── watch/         # 手錶分頁：新增／刷新／刪除 token、關門權限、分享訊息
│   │   ├── control/       # 控制分頁：遠端開/關/停，門狀態由最新紀錄推算；AddToHomeScreen 提示＋教學（只在 iOS 瀏覽器）
│   │   └── login/page.tsx # 管理員登入頁
│   └── api/
│       ├── webhook/route.ts       # POST /api/webhook - LINE Bot 入口
│       ├── auth/[...all]/route.ts # Better Auth（註冊、登入、Apple callback、App idToken 登入）
│       ├── app/v1/account/route.ts # GET 我的帳號 / DELETE 刪除帳號（iOS App，Bearer token）
│       ├── watch/{open,close}/route.ts # POST - Apple Watch 捷徑開門／關門（邏輯在 lib/watch.ts）
│       ├── door/
│       │   ├── open/route.ts      # 舊網址，轉給 /api/watch/open
│       │   ├── verify/route.ts    # POST - 驗密碼＋開門，回關門 token
│       │   └── close/route.ts     # POST - 用 token 關門或緊急停止（action: close/stop）
│       └── admin/
│           ├── door/route.ts      # POST - 後台控制分頁開/關/停
│           ├── login/route.ts     # POST 登入 / DELETE 登出
│           ├── members/route.ts   # GET LINE 成員＋上次使用＋啟動碼
│           │   └── [id]/route.ts  # PATCH 開通/停用（換 Rich Menu、推播通知）/ 忽略申請
│           ├── watch-tokens/route.ts # GET 清單 / POST 新增（回一次明文）
│           │   └── [id]/route.ts  # PATCH 關門權限、刷新 / DELETE 刪除
│           ├── activation-codes/route.ts # POST 產生啟動碼
│           │   └── [id]/route.ts  # DELETE 作廢
│           └── codes/route.ts     # GET 清單(含次數) / POST 新增
│               └── [id]/route.ts  # PATCH 編輯/停用 / DELETE 刪除
├── lib/
│   ├── supabase.ts        # Supabase client
│   ├── mqtt.ts            # publishMQTT(gate, action)（5 秒逾時）
│   ├── door.ts            # triggerDoor：發 MQTT，after() 寫紀錄＋Bark（所有開關門都走這裡）/ actedRecently
│   ├── watch.ts           # 手錶捷徑：驗 token、冷卻、回純文字
│   ├── watch-tokens.ts    # watch_tokens：產生（只存 hash）、Bearer 比對、範本連結
│   ├── gates.ts           # getDefaultGate / getGateById（多租戶的門）
│   ├── db.ts              # pg Pool（DATABASE_URL，給 Better Auth）
│   ├── user-auth.ts       # Better Auth：Email／密碼 + Sign in with Apple + bearer（App 帳號）
│   ├── accounts.ts        # requireAppUser（App API 驗 bearer）/ deleteAccount（含撤銷 Apple）
│   ├── apple.ts           # Apple client secret JWT / 撤銷授權
│   ├── guest-name.ts      # 訪客名字：清理、顯示名稱、localStorage（client-safe）
│   ├── access.ts          # logAccess / notifyBark / sendBark / ACTION_LABEL（共用）
│   ├── line.ts            # LINE 回覆/推播/個人資料/個人 Rich Menu 切換
│   ├── members.ts         # 開通、停用、申請、啟動碼兌換（webhook 與後台共用）
│   └── auth.ts            # HMAC signToken/verifyToken / requireAdmin / clientIp
├── scripts/
│   ├── schema.sql         # Supabase 資料表 DDL（可重複執行）
│   ├── setup_rich_menu.sh # 建立「尚未綁定／已綁定」兩種 Rich Menu
│   ├── rich-menu/         # Rich Menu 圖片的 HTML 原稿 + render.sh（Chrome headless 截圖）
│   └── app-icon/          # 主畫面圖示 HTML 原稿 + render.sh → public/apple-touch-icon.png、icon-192/512.png
├── public/
│   └── line-rich-menu-{unbound,bound}.png # LINE Rich Menu 圖片（render.sh 產生）
├── .env.local             # 所有密碼（不進 git）
└── CLAUDE.md
```

## 接線配置

### ESP32 → 繼電器模組（HW-316）左側控制腳

| ESP32 | 繼電器針腳 |
|-------|-----------|
| GND | GND |
| 5V (VIN) | VCC |
| GPIO 26 | IN1 → 開門（M1） |
| GPIO 27 | IN2 → 關門（M2） |
| GPIO 14 | IN3 → 停止（M3） |

黃色 Jumper 保持原位（VCC/JD-VCC 連在一起）。韌體為 Active LOW，GPIO 預設 HIGH，觸發時拉 LOW 500ms。

### 繼電器模組右側螺絲端子 → 鐵捲門控制器端子台

每個繼電器接 NO + COM 兩個孔（模擬按鍵點動）：

| 繼電器 | NO 孔 | COM 孔 | 鐵捲門端子 |
|--------|-------|--------|-----------|
| M1 | → 「上」端子 | → 「外線」端子 | 開門 |
| M2 | → 「下」端子 | → 「外線」端子 | 關門 |
| M3 | → 「停」端子 | → 「外線」端子 | 停止 |

「外線」（COM）用短線串接 M1/M2/M3 的 COM 孔後拉一條到端子台。M4 不使用。

鐵捲門控制器端子台標籤（由左到右）：上 / 下 / 停 / 單 / 外線 / 紅外線 / 鍵

## Supabase 資料表

### `gates`（多租戶：每扇門一筆）
| 欄位 | 型別 | 說明 |
|------|------|------|
| `id` | uuid | 主鍵 |
| `slug` | text | 唯一；自家的門是 `home`（預設 gate） |
| `name` | text | 顯示名稱 |
| `mqtt_topic` | text | ESP32 訂閱的 topic（預設 gate 是 `home/garage`） |
| `created_at` | timestamptz | 建立時間 |

> `door_codes`、`access_logs`、`activation_codes` 都有 `gate_id`（not null，預設值 `default_gate_id()` = 預設 gate）。
> LINE Bot、公開密碼頁 `/`、後台目前都只服務預設 gate；`users`（LINE 成員）也是對預設 gate 的開通狀態。
> 關門 token 簽了 `gateId`，舊 token 沒有就當預設 gate。

### `auth_users` / `auth_sessions` / `auth_accounts` / `auth_verifications`（App 帳號）
Better Auth 的表（欄位 camelCase，SQL 在 `scripts/schema.sql` 第 6 段）。跟 LINE 成員的 `users` 是兩套，之後用 `gate_members` 連到門。
所有本專案的表都開了 RLS 且沒有 policy：只有 service role 和直連 Postgres 讀得到。

### `users`
| 欄位 | 型別 | 說明 |
|------|------|------|
| `line_user_id` | text | LINE userId（主鍵） |
| `display_name` | text | LINE 顯示名稱 |
| `is_active` | bool | 是否有權限（預設 false；後台開通或輸入啟動碼） |
| `is_admin` | bool | 管理員（「誰來了」「後台」只回給管理員；在 Supabase 手動設） |
| `requested_at` / `requested_via` | timestamptz / text | 按「申請使用」或沒權限時按開門 → 後台「等待開通」 |
| `dismissed_at` | timestamptz | 管理員在等待開通按「忽略」 |
| `activated_via` / `activation_code_id` / `activated_at` | text / int8 / timestamptz | 怎麼開通的（`manual` / `code`） |
| `created_at` | timestamptz | 建立時間 |

### `access_logs`
| 欄位 | 型別 | 說明 |
|------|------|------|
| `id` | int | 自動遞增 |
| `line_user_id` | text (nullable) | 操作者 LINE userId（網頁開門為 null） |
| `display_name` | text | 操作者名稱（快照；網頁開門為 `🔑 標籤`） |
| `action` | text | `open` / `close` / `stop` |
| `status` | text | `success` / `denied` |
| `source` | text | `line` / `web` / `watch`（預設 `line`） |
| `code_id` | int (nullable) | 網頁開門對應的 `door_codes.id` |
| `created_at` | timestamptz | 操作時間 |

### `watch_tokens`（Apple Watch 捷徑 token）
| 欄位 | 型別 | 說明 |
|------|------|------|
| `id` | int8 | 自動遞增主鍵 |
| `name` | text | 誰在用，紀錄顯示 `⌚ 名字` |
| `token_hash` / `token_hint` | text | SHA-256 hex（唯一）/ 末 4 碼 |
| `can_close` | bool | 能不能用手錶關門（預設 true） |
| `last_used_at` / `revoked_at` | timestamptz | 上次使用 / 刪除時間 |

### `door_codes`（網頁密碼）
| 欄位 | 型別 | 說明 |
|------|------|------|
| `id` | int8 | 自動遞增主鍵 |
| `code` | text | 6 位數字密碼 |
| `label` | text | 標籤（例如「媽媽」），顯示在誰來了/後台 |
| `valid_from` / `valid_until` | timestamptz | 可用時間區間 |
| `is_active` | bool | 是否啟用（管理員可手動停用） |
| `created_at` | timestamptz | 建立時間 |

### `door_attempts`（速率限制）
| 欄位 | 型別 | 說明 |
|------|------|------|
| `id` | int8 | 自動遞增 |
| `ip` | text | 來源 IP |
| `created_at` | timestamptz | 失敗嘗試時間 |

> 同 IP 10 分鐘內密碼錯誤超過 10 次 → `/api/door/verify` 回 429 擋下。
> 啟動碼也共用這張表（`ip` 存 `line:<userId>`），同一個 LINE 帳號 10 分鐘內輸錯 5 次就先擋。

### `activation_codes`（LINE 啟動碼）
| 欄位 | 型別 | 說明 |
|------|------|------|
| `code` | text | 6 位數 |
| `label` | text | 給誰用（只給管理員看） |
| `max_uses` / `used_count` | int | 可用次數（null = 不限）/ 已用次數 |
| `expires_at` | timestamptz | 過期後不能再兌換，已開通的人不受影響 |
| `revoked_at` | timestamptz | 管理員作廢 |

## LINE 成員開通流程

- 預設 Rich Menu「尚未綁定」：**輸入啟動碼**／**申請使用**。開通的人個別綁「已綁定」選單（開門／關門／停止），停用就解除綁定回到預設。
- **啟動碼**：後台產生（次數 1／5／不限、期限 1 小時／1 天／7 天），分享訊息給朋友；朋友在 LINE 傳 6 位數 → 馬上開通、換選單、Bark 通知管理員。
- **申請使用**：沒啟動碼的人按「申請使用」（或沒權限時按開門）→ 後台「等待開通」＋ Bark（10 分鐘內重複不再推）。管理員按「開通」→ 換選單＋ LINE 推播通知對方。

## 網頁密碼開門流程

- **公開頁 `/`**：訪客輸入 6 位數密碼 → `POST /api/door/verify`。密碼正確、`is_active`
  且現在落在區間內 → 發 MQTT `open`、寫 `access_logs`(source=web)、發 Bark 推播，回傳
  短效**關門 token**（HMAC 簽 `code_id`，最長 30 分或到密碼到期）。畫面顯示關門按鈕
  與「記得幫我關門」提醒；按關門 → `POST /api/door/close`（帶 token）發 MQTT `close`。
- **後台 `/admin`**：用 `ADMIN_PASSWORD` 登入（HMAC 簽章 httpOnly cookie，30 天；主畫面 App 跟 Safari 不共用 cookie，要各登入一次）。可
  新增/停用/刪除密碼、看每組密碼成功開門次數。所有 `/api/admin/*` 都先 `requireAdmin`。
- **訪客名字**：共用密碼多人在用時，`/` 會先請訪客填名字（只需填一次，存在手機
  localStorage）。名字送到 verify、簽進關門 token，紀錄與推播顯示成 `🔑 小明（週二 Bachata 課）`。
  名字是自填的，只用來分辨熟人，不是身分驗證。
- 安全：6 位數字靠「時間區間 + IP 速率限制」降風險；關門 token 過期需重新輸密碼。

## Apple Watch 捷徑開門／關門

- token 在後台「管理 → 手錶」建立：每人一組，`watch_tokens` 只存 SHA-256，明文只在建立／刷新時顯示一次。可個別關掉關門權限（打 close 回 `沒有關門權限`）、刷新、刪除。
- 捷徑 App「取得 URL 的內容」直接打 `POST /api/watch/open` 或 `/api/watch/close`，標頭 `Authorization: Bearer <token>`。手錶自己跑捷徑（網路經過 iPhone），不用叫醒任何 App。舊的 `/api/door/open` 仍可用。
- 關門看不到門下，關門捷徑建議在捷徑裡加一步「要求確認」防誤觸。不做停止。
- 同一個動作 10 秒內任何來源做過就回 `冷卻中，請稍後`（查 `access_logs`）；開、關各自冷卻，誤關時能馬上開門補救。驗證失敗記在 `door_attempts`（`ip` 存 `watch:<ip>`），同 IP 10 分鐘 10 次回 429。
- 回應：`已開門` / `已關門` / `冷卻中，請稍後` / `驗證失敗` / `嘗試太多次` / `發送失敗，請再試一次`（失敗也發 Bark）。
- 「已開門／已關門」代表 HiveMQ 收到了，不保證 ESP32 收到（ESP32 沒有回報）。

## LINE 指令對應

| LINE 傳的字 | MQTT 訊息 | 動作 |
|------------|-----------|------|
| 開門 / 開 | `open` | 鐵捲門上升 |
| 關門 / 關 | `close` | 鐵捲門下降 |
| 停 | `stop` | 停止 |
| 誰來了 | （查詢）| 只有管理員：顯示最新 5 筆成功操作紀錄（相對時間） |
| 後台 / admin | （查詢）| 只有管理員：回後台網址 |
| 輸入啟動碼 / 6 位數 / 申請使用 | — | 尚未開通的人用（見「LINE 成員開通流程」） |

## 開發環境

- ESP32 韌體：Arduino IDE 2.3.9，板子選 `ESP32 Dev Module`，Port `/dev/cu.usbserial-0001`
- 需安裝的 Arduino 函式庫：`PubSubClient by Nick O'Leary`
- Next.js dev server：`npm run dev`（port 3005，因為 3000 被佔用）
- 本機測試外網穿透：`cloudflare tunnel` 或 `ngrok http 3005`
