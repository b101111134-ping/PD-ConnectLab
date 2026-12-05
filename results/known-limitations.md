# 已知限制與尚未通過項目

- 本機終端網路／權限限制阻止 ESP32 core 下載；本機 CLI compile、host C++ test、headless Edge 不計 pass。Wokwi 編譯／C++ 測試為不同平台證據。
- Wokwi 實際初始版本速度約 2–3%，使 3 秒模擬 heartbeat 及 9 秒 keepalive 與 Broker 真實時鐘不一致，已觀察 LWT／重連反覆。正調整 CPU 與診斷本地迴圈；未宣稱符合 p95≤200ms 或重連10秒。
- 實際操作 GPIO、OLED／RGB／聲音仍需回歸；不能用 unit pass 代替。
- 本次 QoS0，無 ACK／可靠 Outbox／持久資料庫，不保證歷史補傳。事件最多1000筆，需自行匯出。
- 公共 Broker 不提供身分認證隔離，topic識別可偽造；ESP32 使用 TCP，只能傳合成訓練資料。
- MQTT.js 本地 bundle 因下載受限尚未存入；loader 提供固定版本 CDN fallback，CDN不可用時 Live 保持未連線。
- 原全流程 HTML 未取得，20項頁明確標示重建；未沿用原九項測試結果。
- 銅箔僅概念 SVG，未進行實體接線、撤回偵測、ESD、機械耐久或無菌驗證。
- 人工評核、臨床效果、P1可靠度、1000筆≥99%／8小時測試皆不在已完成範圍。
