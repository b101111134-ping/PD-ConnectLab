# MQTT.js

版本固定為 5.10.4；上游 https://github.com/mqttjs/MQTT.js ，MIT license。
執行 scripts/vendor.ps1 可下載本地 mqtt.min.js 與完整上游 LICENSE.md。
本機網路受限時 mqtt-loader.js 先嘗試本地檔，再載入同版本 UNPKG；失敗時 Dashboard 保持未連線，不生成 Live 資料。
loader 是本專案程式，不是 MQTT.js bundle；不存在的 bundle 不宣稱已 vendor。
