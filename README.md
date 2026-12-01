# Vibe32

Vibe32 是由 ESP32 提供頁面的 AI 程式對話工作台。可進行多輪程式討論與除錯，複製回覆中的程式碼。Windows 透過 USB 橋接讀取板上的頁面，並將對話送至 OpenAI API。

## 安裝與使用

1. 將專案資料夾命名為 `Vibe32`。在 Arduino IDE 安裝 Espressif ESP32 開發板套件，開啟 `Vibe32.ino`。原板使用 `ESP32 Dev Module`，快閃記憶體為 4 MB。
2. 選擇 ESP32 的序列埠並上傳。橋接程式預設使用 `COM4`。若板子使用其他序列埠，修改 `UsbBridge.ps1` 中的連接埠名稱。
3. 在 Windows 執行 `Start-Vibe32.cmd`，保持橋接視窗開啟，並用瀏覽器開啟 [Vibe32](http://127.0.0.1:8765/)。
4. 在網頁的 **AI 設定** 輸入 OpenAI API 金鑰並儲存。預設模型為 `gpt-5-mini`，可在同一個畫面修改。

API 金鑰保留在本機橋接程序的記憶體。橋接重啟後需重新輸入。對話記錄保留在瀏覽器。使用 AI 需讓 Windows 電腦連上網路。