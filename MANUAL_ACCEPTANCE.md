# 最後人工驗收：請使用已儲存的新工程

本次瀏覽器自動控制因無法可靠辨識 Windows 目前網址而被安全機制停止。已完成的編譯、unit、網頁與 MQTT status 證據仍有效；**修正電路後的操作事件閉環尚未驗收**。以下步驟不要求提供密碼或 Token。

1. 開啟 **https://wokwi.com/projects/482578673510427649**。請用這個已儲存的 PD ConnectLab V1.2 工程；原先未儲存的「New ESP32 Project」分頁可能仍顯示第一次 bit() 編譯錯誤，不是交付版本。
2. Run 後將 Wokwi 留在前景，避免背景分頁節流。檢查圖上確實有導線；Serial 顯示 `PASS: 54 ...`、`FSM_SELF_TEST rc=0`、`PDCL 1.2.0` 及 `GPIO raw=000`。這些 unit 訊息不算 Live 操作事件。
3. 確認九顆鍵全放開。Ctrl+click 會把 Wokwi 按鈕黏住，再點一下才能釋放；若先前使用過黏住測試，要先釋放。等 READY。若模擬速度仍低，保持按下至超過30ms**模擬時間**，勿只快速輕點。
4. MQTTX：https://mqttx.app/web-client 。既有連線 PD ConnectLab Live；WSS broker.emqx.io / 8084 / /mqtt / MQTT3.1.1；訂閱 `pdcl/v1/ddfda16c8e8b4f8e97fdc37c2647ac21/esp32-01/#`。Client ID 需與其他用戶端不同。
5. Dashboard：https://b101111134-ping.github.io/PD-ConnectLab/ 。選 Live、run=`ddfda16c8e8b4f8e97fdc37c2647ac21`、device=`esp32-01`，連線。Broker已連線不等於裝置在線；需新 heartbeat。
6. 按 START→放開→HOOK→CAP→RING→TWIST。Serial 預期依序有 seq1–5，state_after 為 WAIT_HOOK、WAIT_CAP、WAIT_RING、WAIT_TWIST、REVIEW_PENDING；progress0、1、2、3、4。再START為END，仍unreviewed。
7. 每一步比對 **Serial / MQTTX / Dashboard 匯出中的同一 event_id、seq、payload**。不能只看燈或預期值。保留實際收到的紀錄再將 T13/T14 標pass。
8. RESET並放開；新Session START×1，先TWIST應錯序鎖存、8紅；或HOOK後FAULT→CONTINUE→TWIST→HELP，進度凍結、first_decision=continue保留、outcome=fault_response_complete。START結束仍未評核。
9. Serial輸入`NET OFF`換行；正常／異常操作仍應改變本地狀態，Dashboard顯示stale/offline。`NET ON`復線顯示最新快照，dropped_count揭露遺失，不應宣稱全部補回。
10. 記錄OLED對應狀態、4/3/1燈色、正常短音／異常兩短音，以及靜音設定。若任何項失敗，保留觀察與Serial，不改寫成通過。

建議檔名：results/serial-normal.jsonl、serial-fault.jsonl、mqttx-received.jsonl、dashboard-export.json。Serial只取以`{`開頭的事件行；其餘GPIO診斷另存log。MQTTX可逐筆複製原始payload，每行一筆JSON。Dashboard按「匯出JSON」。

執行 `node scripts/compare-evidence.mjs <serial.jsonl> <mqttx.jsonl> <dashboard.json>` 比對原始payload；腳本只比對提供的紀錄，不會補造缺失事件。若無法完成，狀態維持blocked。

## V1.2 新增驗收（尚待完成）
先停止 Wokwi，貼入 docs/wokwi-v12.ino 的完整內容至 sketch.ino，保留原接線及函式庫，重新 Run。核對 OLED 1.2、MQTT ONLINE。Dashboard 連線後點 START 一次，接管圖四次，每次確認 Wokwi 本地 LED、OLED、MQTTX 及 Dashboard。MQTTX 可訂閱 cmd/event/status；檢查 event.source=mqtt_command 及 command_id，並與 status.last_command_id 比對。再從 Wokwi 本地按鈕重測，確認兩種輸入均走 FSM。重送同 revision 指令不得推進。斷線時 Dashboard 操作禁用、本地按鍵仍可用。V1.1 紀錄不等於 V1.2 已驗證。
