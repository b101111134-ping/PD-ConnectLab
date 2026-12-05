# G0–G5 工程閘門（持續驗證中）

日期：2026-12-05，版本 1.1.0。最終交付前更新本表；所有 pass 僅適用標註平台。

| Gate | 現況 | 證據與下一步 |
|---|---|---|
| G0 | partial / alternatives available | preflight.md；本機工具可用，終端下載受限；以已登入 Wokwi 網頁編譯替代。真實 MQTTX 已收到 Wokwi status，終端 probe 則因 DNS 失敗。 |
| G1 | pass（ESP32 simulator unit / Linux CI）/ local CLI blocked | 同一份 C++ 54 斷言於Wokwi及GitHub Linux CI實際通過。最新有界GPIO驅動版已於Wokwi編譯、啟動；本機CLI仍缺core，compile.log為真實失敗紀錄。 |
| G2 | blocked（最後人工互動回歸） | 修正Dxx/RX2、Serial連線路徑字串→陣列；導線已實際出現。新版已啟動，GPIO/OLED/LED/聲音回歸尚未完成，瀏覽器控制因無法可靠辨識Windows網址而停止。見MANUAL_ACCEPTANCE.md。 |
| G3 | partial | MQTTX實收status及LWT；操作event及完整normal/fault三端比對仍未執行完成。沒有生成假的serial-normal或mqttx事件證據。 |
| G4 | partial（UI通過，操作Live待驗） | 7組Node測試、手機/16:9無水平溢出、全流程20項、Demo/Live隔離及JSON下載均實測。Dashboard實收Live IDLE/status_seq9及offline，但events=0；不視為操作閉環通過。 |
| G5 | deployed / partial acceptance | 獨立repo已提交來源；Pages main/docs的真實URL內容已確認，workflow成功；交付操作及證據文件。整體課堂可用性尚待G2/G3/G4人工驗收。 |

## 證據分類

- unit：tests/fsm_test.cpp 在 ESP32 simulator 執行，及 Node model/full-flow 測試。
- simulation：Wokwi cold boot / circuit interaction，必須另留實際觀察。
- live：MQTTX 真實收到的 Broker payload，不與合成 fixture 混用。
- probe：獨立 pdcl/probe topic 的 TCP/WSS 探測，不能代替 T13/T14。
- local_demo：Dashboard 人工離線合成展示，不能作為韌體或 live 證據。

測試初期誤用 bit() 與 Arduino 巨集衝突、DevKit V1 裸數字 pin ID 不成立，均保留失敗紀錄；修正仍需實際回歸。
