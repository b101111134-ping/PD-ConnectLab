# 實際已部署瀏覽器測試

日期：2026-12-05（Asia/Taipei），Edge，GitHub Pages 第一版 commit fcf71e712bd261398e8221ba416d9144188308e0。

- 真實 URL https://b101111134-ping.github.io/PD-ConnectLab/ 顯示「PD ConnectLab｜即時訓練觀測台」及 V1.1 新版內容；不是從預測網址推斷部署成功。
- GitHub Pages workflow 47533454511：completed / success。設定頁實際選擇 Deploy from a branch → main → /docs，出現 GitHub Pages source saved。
- Dashboard 實際 WSS 連線與精確訂閱成功，顯示「Broker 已連線／等待裝置 heartbeat」。這項只代表連線與訂閱，尚不能代替 T14 同一操作 event 比對。
- 390×844：innerWidth=390、documentElement.scrollWidth=375；無水平溢出，實際截圖檢查可讀。1600×900：innerWidth=1600、scrollWidth=1585；無水平溢出。測後已 reset viewport。
- 本機 Demo：實際連續點六次「下一步」，REVIEW_PENDING、progress=4、三色共8顆；再注入異常→繼續→求助，8顆紅燈、first_decision=continue seq8、異常應對完成待評核。這是 **local_demo 合成 UI 測試**，不是韌體／MQTT 成功。
- Demo 點「匯出 JSON」：瀏覽器下載事件攔截逾時，但實際在 Downloads 發現 pdcl-local_demo-1796483154377.json（9345 bytes）；已複製到 local-demo-export.json，實際檢查 source=local_demo、9 events、fault_response_complete、first_decision=continue。
- 切回 Live：實際確認 state=等待裝置快照、timeline=0 rows、Demo controls hidden；重新連線不殘留合成資料。
- 全流程 https://b101111134-ping.github.io/PD-ConnectLab/full-flow.html ：實際點擊全部20按鍵。讀到 4/20階段2、7/20階段3、12/20階段4、17/20階段5、20/20階段5；結尾「20項情境事件完成 · 仍未評核」。頁面明確標示原HTML未取得、依V1.1重建、不發MQTT。

截圖已於操作對話中實際顯示；本地 screenshots/ 尚無保存 PNG，因此不宣稱有本地截圖檔。全螢幕按鈕與 CSV 下載另列待測，不以尺寸測試代替全螢幕成功。
