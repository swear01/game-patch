# ibb & obb

讓 Steam Windows 版（App 95400）能在 Apple Silicon Mac 的 CrossOver 上執行。Mac 原生版只有 32 位元，新版 macOS 無法開啟。補丁是放在遊戲目錄的 `opengl32.dll`，不改動遊戲原有檔案。

- **黑屏**：遊戲刪除並重用 index buffer 後，Apple 的 OpenGL 驅動會讀到錯誤的索引而崩潰，之後 shader 全部建立失敗。`proxy.c` 保留一份索引副本，繪圖時直接從記憶體傳入。
- **音樂雜音與高 CPU**：`fmodex.dll` 的殘響和 MPEG 解碼使用 x87 指令，經 Rosetta 轉譯後來不及算完。`x87_to_sse2.py` 將其中五個函式轉成 SSE2，`patch.c` 在載入時接上。
- **卡頓**：`ibbobb.exe` 的向量、矩陣與亂數函式沒有內嵌，也使用 x87 指令。`math.c` 重寫其中 26 個並以 SSE2 編譯，並在遊戲程式執行前接上。
- **關卡中的停頓**：每生成一個動畫物件，遊戲就逐一走訪全部動畫的鏈結串列，`math.c` 改為平行讀取，並重寫裁切關鍵影格的迴圈。遊戲也不斷重新編譯相同的 Cg shader，其中大多從未載入就丟棄，`shader.c` 留下這些 shader，下次要求相同原始碼時直接交回。

## 建置與安裝

需要 CrossOver、Python 3 和 mingw-w64（`brew install mingw-w64`）。`build.sh` 只接受以下版本的 `fmodex.dll`，產物內含由它轉譯的程式碼，因此只在本機建置，不隨 repo 散布。

- `ibbobb.exe` SHA-256 `31dc42d33585ff2825b33ec43baaa93e48ab4c400c9f6164ee1a8392b2c19d34`（版本不同時略過 `math.c`）
- `fmodex.dll` SHA-256 `ecc66670c7e6798c0dd34909e3911fe29f897d56ac7f2ff48473792abd6061cf`

關閉遊戲後執行：

```bash
game="$HOME/Library/Application Support/CrossOver/Bottles/Steam/drive_c/Program Files (x86)/Steam/steamapps/common/ibbandobb"
./build.sh "$game"
./install.sh install "$game"
```

bottle 不叫 `Steam` 時，在最後加上它的名稱。安裝程式會在 bottle 登錄檔為 `ibbobb.exe` 設定使用此 DLL，並停用 Steam overlay。遊戲目錄的 `ibbfix.log` 出現 `fmod: attach, 5` 表示音效補丁已套用，`math: 31` 表示運算補丁已套用，`shader cache: 1` 表示 shader 補丁已套用。

設定環境變數 `IBBFIX_STATS=1` 會在該檔每 600 幀記錄一次幀時間，`IBBFIX_NOMATH=1` 和 `IBBFIX_NOSHADERCACHE=1` 分別停用運算與 shader 補丁以供比較。

還原：`./install.sh restore "$game"`。還原會刪除這兩項登錄檔設定，若安裝前已自行設定過，需再手動加回。

## 驗證

環境為 M5 MacBook Air、macOS 27.2.1、CrossOver 26.3。

- 遊戲可進入主選單和關卡，沒有黑屏，使用者確認雜音消失。
- 遊戲 CPU 由約 4.6 核降至 1.4–1.8 核，兩次量測的場景不同。
- `./test/run.sh "$game"`（另需 ffmpeg）以單、雙聲道 MP3 和三種喇叭模式，隨機改變音量、聲道、3D 位置及殘響參數，原版與補丁的輸出逐點相同。殘響與解碼函式仍有少數分支未執行到。
- 主選單同一流程各跑約 75 秒：載入後每幀運算由 6–12 ms 降至 2–4 ms，最低 fps 由 73 升至 114，超過 25 ms 的幀由 116 降至 2（不含啟動後的第一段統計）。
- `math.c` 的每個函式與原版各比對 30 萬組輸入，包含來源與目的重疊的情況，結果逐位元相同。串列走訪在節點不斷增刪時、裁切迴圈在隨機輸入下，結果也與原版一致。
- 遊戲內建的自動測試模式（`SOAK_TEST`）跑同一段關卡約 115 秒，停用與啟用 `math.c`、`shader.c` 各一次：超過 25 ms 的幀由 1082 降至 27，最長一幀由 192 ms 降至 55 ms。測試時遊戲不在前景。
- shader 補丁的畫面以截圖檢查過前幾個場景，未逐關檢查。
- 透過 Steam 啟動（`steam.exe -applaunch 95400`）可正常套用補丁。
