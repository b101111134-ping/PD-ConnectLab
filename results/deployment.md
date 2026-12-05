# GitHub 與 Pages 部署證據

目標只限 b101111134-ping/PD-ConnectLab；未修改既有 IoT Repository。

- 實際確認 GitHub connector 登入 b101111134-ping，PD-ConnectLab 為公開 repo，具有 admin / push 權限。
- 初始獨立提交已建立：54ee77195761f3fa9d8740a7663f1073de7ded91（僅 .gitignore）。
- 第一批完整程式：fcf71e712bd261398e8221ba416d9144188308e0；CI新增：6ec3739d6561b66139ea59787a4dd10b69bf763d。後續修正與最終證據以main最新commit為準。
- Pages已實際設定Deploy from a branch / main /docs，出現source saved；部署workflow 47533454511與47534962701皆completed/success。
- 實際瀏覽 https://b101111134-ping.github.io/PD-ConnectLab/ ，顯示V1.1即時訓練觀測台；full-flow.html亦實際點完20項。這是已確認部署，不是預測URL。
- 瀏覽器UI後續安全停止不影響已完成的部署；不能因此推論未執行的操作Live驗收已通過。
- 已儲存的 Wokwi URL：https://wokwi.com/projects/482578673510427649 。目前包含 C++ self-test 與待回歸的電路修正；分享網址存在不等於全部功能驗收完成。
