# PD ConnectLab V1.2

ESP32 虛擬接管訓練：**實際按鍵 → C++ FSM → RGB / OLED / 蜂鳴器 → MQTT → MQTTX 與唯讀 Dashboard**。

非臨床 APD 訓練原型，只使用合成資料。四項位置代理訊號不代表無菌、清潔或扭力驗證；所有完成結果均為 **unreviewed／未評核**。不得連接真實醫療設備。

## 目前驗證狀態

- Wokwi 已實際編譯、啟動，並執行同一份 C++ FSM/input 測試：54 個斷言通過。測試原始輸出有 host-unit 標籤錯誤，實際平台為 ESP32 simulator，見 results/fsm-wokwi-unit.log。
- Node.js 7 組 parser／時間線／全流程／電路格式 unit 測試通過，見 results/browser-model-unit.log；GitHub CI 也已實際執行原始 C++ 54 斷言，見 results/ci-unit.log。
- 本機終端 DNS／網路受限，ESP32 core 安裝及本機 Arduino CLI 編譯尚 blocked；已有獨立安裝與 build script。
- MQTTX 與已部署 Dashboard 均已實收 ESP32 status／LWT；修正電路連線後的操作 event 三端比對尚未完成，不能宣稱 T13/T14 完整通過。瀏覽器自動控制被安全檢查停止，最後人工驗收見 [MANUAL_ACCEPTANCE.md](MANUAL_ACCEPTANCE.md)。
- **各項最終狀態以 [results/gates.md](results/gates.md)、[test-results.csv](results/test-results.csv) 為準**。沒有將 unit、合成 Demo 或文件產生計作真實 MQTT 成功。

## 直接開啟與親自操作

實際建立的 [Wokwi 專案](https://wokwi.com/projects/482578673510427649)；按 Run 後等待 READY。範例檔 original.txt / diagram-original.txt 只作舊範例備份，不參與編譯。

1. V1.2：所有按鍵先放開；按 **START** 一次，前置基線通過即進入 WAIT_HOOK。
2. 依序 **HOOK → CAP → RING → TWIST**。進度 1/2 僅下排藍，3 藍＋綠，4 加頂部金黃。REVIEW_PENDING 仍未評核；START 才進 END。
3. RESET，放開所有鍵，再 START 一次。HOOK 後按 FAULT，全部紅燈；CONTINUE 保留首次不當選擇，HELP 完成異常應對，首次 continue 不被覆寫。START 結束仍未評核。
4. 錯序（如先 TWIST）會鎖存；重按已完成的事件只記 duplicate_ignored。同批歧義僅一筆 ambiguous，RESET 優先。
5. Wokwi 圖面有焦點時可使用 S / R / 1 / 2 / 3 / 4 / F / H / C。**滑鼠可點擊為主要操作方式**；若模擬速度偏低，按鍵需保持足夠模擬時間達 30 ms，勿將主機時間當裝置延遲。
6. Serial 輸入 `NET OFF` 或 `NET ON` 後送出換行。只停啟網路，不控制 FSM。斷線資料不保證補傳；下次 status 顯示 dropped_count。

## 三個視窗共用配置

每次正式演示先產生新 run_id（128-bit），本專案目前的合成測試 run 如下；run_id 是隔離識別碼，不是憑證。

| 設定 | Wokwi firmware | MQTTX Web | Dashboard |
|---|---|---|---|
| run_id | ddfda16c8e8b4f8e97fdc37c2647ac21 | 同左 | 同左 |
| device_id | esp32-01 | 同左 | 同左 |
| Broker | broker.emqx.io:1883 | wss://broker.emqx.io:8084/mqtt | 同左 WSS |
| 版本 | MQTT 3.1.1 | 選 3.1.1 | protocolVersion 4（MQTT 3.1.1） |
| Topic | pdcl/v1/RUN/DEVICE/event、status | pdcl/v1/RUN/DEVICE/# | 精確訂閱 event、status |
| Client ID | 含 boot_id，每次不同 | pdcl-mqttx-任意唯一字串 | 每頁 crypto.randomUUID |

MQTTX 真正用戶端入口是 [mqttx.app/web-client](https://mqttx.app/web-client)，`/web` 是介紹頁。New Connection → Name → wss / broker.emqx.io / 8084 / /mqtt → MQTT Version 3.1.1 → Connect → New Subscription → 貼上完整 topic → QoS0。

先讓 MQTTX 與 Dashboard 訂閱，再啟動 Wokwi Session。只有 Serial、MQTTX、Dashboard 的 **同一 event_id／seq／payload** 比對成功才算 T13/T14 通過。連線圖示、預測封包或本機 Demo 都不能代替。

## 本機網頁與測試（不用 npm 也可執行）

```powershell
node --test tests/model.test.mjs
node scripts/serve.mjs
# 開啟 http://127.0.0.1:4173
node scripts/mqtt-probe.mjs
```

若受限環境的 loopback 與桌面瀏覽器隔離，改在一般 PowerShell 執行 serve，或使用實際部署後的 Pages。probe 使用獨立 `pdcl/probe/<random>`，不混入 Live。結果保存 results/mqtt-preflight.json；失敗亦保存實際原因。

預設 Live／未連線，只有收到合法封包才顯示資料。畫面樹以 status 為權威；事件只補歷史。切換 Demo 會斷線並清空隔離資料，演示匯出標記 local_demo。20 項頁為未取得原 HTML 後的**重建獨立模擬**，不發 MQTT。

## Arduino CLI 與可重現匯入

```powershell
# CLI 不在 PATH 時，傳入已存在工具的完整路徑
./scripts/setup.ps1 -Cli ../tools/arduino-cli.exe
./scripts/build.ps1 -Cli ../tools/arduino-cli.exe
./scripts/test-fsm.ps1 -Compiler 'g++'
python scripts/make-artifacts.py
python scripts/prepare-wokwi.py
```

setup 只使用專案 `.arduino/`，core **esp32:esp32 3.3.12**、FQBN **esp32:esp32:esp32**；Arduino CLI 使用 staging/sketch/sketch.ino 正確名稱。完整來源在 firmware/，本機的版本核心與函式庫記錄及編譯 log 應由成功執行的 script 產生。不同於「設定版本」，Wokwi 的實際版本須以它的編譯結果核對。

鎖定 libraries.txt：PubSubClient 2.8、ArduinoJson 7.4.2、SSD1306 2.5.15、GFX 1.12.4、BusIO 1.17.4。LED 改用 Classic ESP32 專用的有界 GPIO 波形（firmware/tree.h），避免 RMT 後端無限等待；僅有狀態改變時傳送，實體波形時序仍未測量。Wokwi 網頁先前載入的未使用 NeoPixel 函式庫不參與目前程式。

沒有 CLI token 的**網頁匯入備案**：

1. `python scripts/prepare-wokwi.py` 產生 build/wokwi/，將相同 C++ 檔案合併為單一 sketch.ino，避免逐檔貼入出錯。
2. Wokwi New ESP32 Project，先將原 sketch.ino 改為 original.txt、原 diagram.json 改為 diagram-original.txt（檔案分頁旁下拉 → Rename）。
3. 下拉 → Upload file(s) → 選 build/wokwi/sketch.ino、diagram.json、libraries.txt。Wokwi 不會自動覆寫同名檔，必須先處理舊檔。
4. Run，檢查編譯、OLED READY、全暗與 Serial。若要重跑 C++ 斷言，使用 build/wokwi/selftest.ino.txt 的內容取代 sketch.ino；此為測試包，非假 GPIO 或 MQTT 資料。
5. 登入帳號 Save 後才有真正分享 URL。wokwi.toml 為可選 CLI 使用，指向 build 的真實 bin/elf；沒有編譯產物／token 就不要宣稱 CLI 已執行。

以 `./scripts/new-run.ps1` 產生被 .gitignore 排除的 config.local.h，重新 prepare-wokwi 並匯入。Dashboard、MQTTX 同步改 run_id；公開預設配置保留為範例。引導／自主模式及靜音在 config.example.h 設定；local override 前先 #undef 對應巨集。

## BOM 與接線

| 元件 | 數量 | ESP32 GPIO / Wokwi DevKit V1 pin |
|---|---:|---|
| ESP32 DevKit V1 | 1 | 以實際 part `wokwi-esp32-devkit-v1` 為準 |
| START / RESET | 2 | 32 / D32；33 / D33 |
| HOOK / CAP / RING / TWIST | 4 | 18/D18、19/D19、23/D23、27/D27 |
| FAULT / HELP / CONTINUE | 3 | 25/D25、26/D26、14/D14 |
| WS2812 NeoPixel | 8 | 13/D13 → led0 DIN；DOUT 串接至下一顆 DIN；下排 0–3、中排 4–6、頂部7 |
| SSD1306 OLED | 1 | 21/D21 SDA、22/D22 SCL、0x3C、3V3/GND |
| Piezo buzzer | 1 | **16/RX2** 正端2、GND 負端1 |

所有按鍵 1.l 至 GPIO，2.l 至 GND，INPUT_PULLUP。**V1 的 pin ID 是 Dxx，不是裸數字；GPIO16 名稱是 RX2。**Wokwi NeoPixel VDD 接 VIN、VSS 共地只代表模擬；實體需另設 5V 電源、電平轉換、電流限制及保護。

## 工程實作與資料限制

- 單一 fsm.reduce 寫入狀態；30 ms 去彈跳，冷啟動／RESET 要求穩定釋放。abort 事件先保存舊 Session，才清空。毫秒採 unsigned 差值。主迴圈讓出10ms、LED/OLED只在狀態改變時更新。GPIO診斷及單元測試輸出與訓練JSON事件分開。
- Wi-Fi 與 PubSubClient 由獨立 FreeRTOS task 獨占；事件 queue 32 項，非阻塞，事件快照無生命週期不明指標；最新狀態有獨立 mailbox。計數用 atomic。失敗／離線明確計 drop。
- QoS0、event retain=false、status retain=true、LWT offline、3 秒 heartbeat。這是 best effort；沒有 ACK、持久 Outbox 或保證補傳。
- Dashboard 10 秒無新 status 顯示 stale；首次 retained 只顯示快照，需非 retained heartbeat 確認 boot；舊 boot／舊 status_seq／LWT 不倒退新畫面。斷 broker 和裝置 offline 分開。
- 校驗大小／型別／enum／ID／event_id；textContent 顯示封包；去重、衝突與缺號可觀測。最多 1000 事件，重整不持久。匯出附 source／received_at；不以兩台時鐘相減報單向延遲。
- MQTT.js 固定 5.10.4。執行 `./scripts/vendor.ps1` 優先放本地 bundle 及上游授權；下載被擋時 loader 退回同版本 UNPKG。失敗只顯示未連線。公共 Broker 只傳合成資料，run/device 名稱不是身分認證，瀏覽器 WSS 亦不保護 ESP32 TCP 段。

## GitHub Pages 部署與復原

只使用 **b101111134-ping/PD-ConnectLab**。先檢查目的 remote／既有 main 歷史，不 force push，不修改 IoT Repository。

Settings → Pages → Deploy from a branch → main → /docs → Save。docs/.nojekyll、所有資產相對路徑已備妥。必須實際看到 URL 的新版本內容才可標示部署成功；部署記錄見 results/deployment.md。

復原：RESET 並放開所有鍵；需要全新 boot 時 Stop/Run；broker 異常檢查同 run/device、端點及訂閱，不能靠改 Dashboard 點燈解鎖。外網失敗時用 Wokwi 本地 OLED／RGB／Serial；Wokwi 本身不可用時用明確標示的離線全流程頁或**先前真實錄製**證據，沒有錄製就不宣稱有。

## 素材與參考

本專案 SVG、介面與程式為新建成果；未包含原始課堂報告、個資、病人資料或不明授權原 HTML。原六份工程需求在本機保留，公開發佈清單另經篩選。

- [Wokwi 按鍵／接腳與快捷鍵](https://docs.wokwi.com/parts/wokwi-pushbutton)
- [NeoPixel](https://docs.wokwi.com/parts/wokwi-neopixel)、[OLED](https://docs.wokwi.com/parts/board-ssd1306)、[Buzzer](https://docs.wokwi.com/parts/wokwi-buzzer)
- [Wokwi Wi-Fi](https://docs.wokwi.com/guides/esp32-wifi)、[Espressif Core 安裝](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)
- [PubSubClient](https://github.com/knolleary/pubsubclient)、[MQTT.js](https://github.com/mqttjs/MQTT.js)
- [EMQX 公共 Broker](https://www.emqx.com/en/mqtt/public-mqtt5-broker)

銅箔圖為概念，尚未實體測試；詳見 [copper-foil-concept.svg](docs/copper-foil-concept.svg)。

## V1.2 互動更新（待實機回歸）
- Wokwi 舊分享專案不會隨 GitHub 自動更新。請停止模擬，將 [單檔韌體](docs/wokwi-v12.ino) 的全部內容貼入 Wokwi sketch.ino；保留 diagram.json / libraries.txt，按 Run，確認 OLED 1.2。勿保留會重複編譯的舊 .cpp/.h。
- Dashboard Live 模式訂閱 status/event，並在新版裝置 heartbeat 到達後開放 cmd。點 START 一次，再依序點接管圖四次。LED 與卡通依裝置快照更新，不做樂觀點燈。
- cmd 為 QoS0、不 retain，boot ID + control_revision 驗證；同一 FSM 處理本地與遠端指令，本地按鍵優先；命令成功以 status.last_command_id 回報。公開 broker 無認證，只限合成訓練資料，不能用於臨床或真實醫療設備。
- V1.1 的測試證據保留，不代表 V1.2 已完成實機、MQTT、Wokwi 編譯驗收。新版本請依 MANUAL_ACCEPTANCE.md 重測。
