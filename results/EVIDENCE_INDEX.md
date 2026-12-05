# 實測證據索引

每個pass只適用自己的平台；完整矩陣見test-results.csv。沒有serial-normal.jsonl、serial-fault.jsonl或MQTTX操作event檔案，因為尚未取得，未建立假檔案。

| 證據 | 來源與可支持的結論 |
|---|---|
| preflight.md | 實際本機工具、權限、替代方案 |
| toolchain-install.log / compile.log | 真實本機下載與編譯失敗；公開版已把個人路徑替換為PROJECT，原始檔在不公開的private/ |
| compile-first-failure.log | 首次Arduino bit()巨集衝突與修正記錄 |
| compile-wokwi.log / fsm-wokwi-unit.log | Wokwi真實編譯/啟動與54個C++斷言；非GPIO/live通過證明 |
| ci-unit.log | GitHub Linux runner實際g++與Node結果摘錄，附run/commit |
| browser-model-unit.log | 本機Node7組實際結果，含無效wire path格式回歸 |
| mqtt-preflight.json | 獨立probe topic的真實失敗，不混入Live |
| mqttx-status-observed.json | 從MQTTX畫面逐字保存的實際status payload；不是operation event |
| dashboard-live-status-export.json | 從已部署Dashboard實際下載；source=live_mqtt、真實IDLE/status、events=0 |
| local-demo-export.json | 從已部署Dashboard實際下載的9筆合成UI演示；source=local_demo，不是Live證據 |
| browser-ui.md | 真實尺寸、全流程20項、模式切換、下載觀察 |
| deployment.md | 真實Repository commits、Pages設定、成功workflow及確認URL |
| gates.md / known-limitations.md | 關卡範圍、未通過、設計調整與現場限制 |

最後一次Wokwi操作已把兩條Serial wire的路徑從空字串修正為陣列，畫面導線確實出現。其後瀏覽器自動控制因Windows網址辨識安全檢查停止；按鍵、OLED、RGB、蜂鳴器、NET OFF/ON及同一operation event三端閉環需依MANUAL_ACCEPTANCE.md完成。此安全停止不是測試通過。

截圖在對話中實際顯示，但本地未保存PNG／錄影；不宣稱有錄製備援。沒有測量本地p95、跨時鐘延遲、功耗、30次重複情境或8小時可靠度。
