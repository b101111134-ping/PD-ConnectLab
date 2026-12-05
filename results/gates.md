# G0–G5 工程閘門（持續驗證中）

日期：2026-12-05，版本 1.1.0。最終交付前更新本表；所有 pass 僅適用標註平台。

| Gate | 現況 | 證據與下一步 |
|---|---|---|
| G0 | partial / alternatives available | preflight.md；本機工具可用，終端下載受限；以已登入 Wokwi 網頁編譯替代。真實 MQTTX 已收到 Wokwi status，終端 probe 則因 DNS 失敗。 |
| G1 | pass（ESP32 simulator unit）/ host blocked | fsm-wokwi-unit.log：同一份 C++ 54 斷言；本機 host compiler 與 CLI build 尚 blocked，不能推論已通過。 |
| G2 | in-progress | 已編譯、啟動及儲存 Wokwi；實際 GPIO／OLED 無回應，修正 Dxx/RX2 及加入診斷後重測中。未將按鍵測試標 pass。 |
| G3 | partial | MQTTX 實收 status 與 LWT，見 mqttx-status-observed.json；操作 event 及完整 normal/fault 比對仍待完成。 |
| G4 | partial | browser-model-unit.log 6 組 Node 測試通過。真實瀏覽器版面／WSS 同一操作事件仍待驗證；headless Edge 啟動失敗不計 pass。 |
| G5 | in-progress | 獨立 repo .gitignore 已初始化；完整來源待上傳；Pages URL 未確認前不宣稱部署成功。 |

## 證據分類

- unit：tests/fsm_test.cpp 在 ESP32 simulator 執行，及 Node model/full-flow 測試。
- simulation：Wokwi cold boot / circuit interaction，必須另留實際觀察。
- live：MQTTX 真實收到的 Broker payload，不與合成 fixture 混用。
- probe：獨立 pdcl/probe topic 的 TCP/WSS 探測，不能代替 T13/T14。
- local_demo：Dashboard 人工離線合成展示，不能作為韌體或 live 證據。

測試初期誤用 bit() 與 Arduino 巨集衝突、DevKit V1 裸數字 pin ID 不成立，均保留失敗紀錄；修正仍需實際回歸。
