# G0 本機環境與權限檢查

檢查日期：2026-12-05（Asia/Taipei）。以下均為實際檢查；工具可見不代表工具鏈完整。

| 項目 | 觀察與處理 |
|---|---|
| 工作區 | 可寫：本專案所在的 PD-ConnectLab 子資料夾。C:/Projects/PD-ConnectLab 可讀規格，但不是授權寫入根目錄；未修改原 IoT。 |
| Shell | PowerShell / Windows |
| Git | 2.56.0.windows.4，可執行；未存取或輸出憑證。 |
| GitHub | connector 實際登入 b101111134-ping；PD-ConnectLab 公開空 repo 有 admin/push 權限。尚須查閱部署證據才能判定 Pages 成功。 |
| Arduino CLI | 工作區既有 tools/arduino-cli.exe 1.5.1 可用，不在 PATH。 |
| 已安裝 cores | arduino:avr 1.8.8、esp8266:esp8266 3.1.2；**本機未裝 ESP32**。 |
| 既有 libraries | DHT、Unified Sensor、ThingSpeak；另一 Arduino 目錄有 PubSubClient。未修改這些共用目錄。 |
| Node.js | v24.22.3；可直接執行 Node test runner，無需 npm。 |
| npm / gh | PATH 無 npm、gh；bundled pnpm 11.25.0 可執行。GitHub 工作走 connector，不依賴 gh。 |
| Python | 3.10.6 可用，用於產生可重現匯入包及 schema。 |
| 本機 C++ | 未發現 host g++；嘗試既有 esp8266 交叉編譯器啟動失敗：Windows DLL relocation error。**不計作編譯通過**。 |
| ESP32 編譯替代 | Wokwi 網頁可存取、已登入；實際首次編譯 core 3.3.12 發現 bit() 巨集衝突，已修正並重試。最終結果見 gates.md。 |
| CLI token | 環境變數未設定；Wokwi CLI 走選配，不購買、不索取明文 token。 |
| MQTTX | Web 已開啟；另發現已安裝 MQTTX Desktop。 |
| 終端網路 | Invoke-WebRequest / Node fetch 無法解析 registry.npmjs.org、downloads.arduino.cc；Resolve-DnsName 回報存取被拒。 |
| 提升權限 | 官方來源探測的 require_escalated 程序未能建立：OS error 5 存取被拒。未繞過 OS 保護或變更安全設定。 |
| TCP / WSS | 使用 scripts/mqtt-probe.mjs 的真實 client，另存 mqtt-preflight.json；成功前不以 port reachable 代替 MQTT。 |
| Browser 測試 | 已有 Playwright，但 headless Edge 在 sandbox 啟動失敗（CoCreateInstance Elevator 80070005）；改用已開啟的瀏覽器。 |

## 缺項安裝方式（不需系統管理員的獨立目錄方案）

1. 有網路的 PowerShell 中執行 `./scripts/setup.ps1 -Cli ../tools/arduino-cli.exe`。只會將 ESP32 core 3.3.12、函式庫及下載快取放入本專案 `.arduino/`。來源為 Arduino 官方索引及 Espressif 官方 stable index，不更動既有 IoT 工具鏈。
2. `./scripts/build.ps1 -Cli ../tools/arduino-cli.exe`，正確 staging/sketch basename、FQBN esp32:esp32:esp32，編譯 log 放 results/compile.log。
3. Node test runner 已足夠跑 parser/流程測試；需要完整 package 依賴時可安裝 Node.js 官方 LTS（包含 npm），再 `npm install`。本次不為 npm 修改全機環境。
4. C++ host 測試可用官方 w64devkit 或既有 g++，以 `./scripts/test-fsm.ps1 -Compiler <g++.exe完整路徑>` 執行。同一份 C++ 測試另可在 Wokwi ESP32 執行；不能用 JS 重寫冒充驗證。
5. Wokwi 網頁匯入無需 CLI token。MQTTX Desktop 已存在，Web WSS 為優先現場方案。

以上是具體安裝與復原命令；本機下載／安裝受限的項目仍標記 blocked，沒有宣稱已安裝。
