# GUI Startup Thread Compatibility

Source evidence:

- `WinMain`: `0x4064e0`
- startup worker `StopThread_0`: `0x406b90`
- shutdown worker `StopThread`: `0x406e30`
- `MyRegisterClass`: `0x4065d0`
- `InitInstance`: `0x406650`
- `WndProc`: `0x406770`
- `CScreen::Open`: `0x410210`
- `CScreen::Add`: `0x410290`
- `CScreen::OnPaint`: `0x410410`
- `CStatus::Update`: `0x41c3c0`

## Recovered Original Shape

- `WinMain` loads title string `0x67` and class/menu/accelerator resource `0x6D`, registers the class, opens the main `CScreen` as `200 x 50`, opens the status screen as `80 x 20`, initializes the window, loads accelerators, and then starts the server worker with `_beginthreadex`.
- Startup worker `0x406b90` calls `CIOException::Disable()`, logs `Server started`, opens DB config, opens exception-mail state, opens the DB, deletes expired type-0 mail, registers IO workers, starts the server, logs the original Korean timestamp ready line, flushes, and enables `CIOException`.
- `WM_CREATE` only starts timer ID `2` at `0x36EE80` ms in the recovered `WndProc`; startup work is not performed inline on the UI thread.
- `WM_COMMAND` `0x8009` calls `CIOException::Disable()`, starts shutdown worker `StopThread` with `_beginthreadex(..., (void*)lParam, ...)`, closes the returned thread handle, switches back to the main screen, kills timer `1`, and invalidates the window.
- Shutdown worker `StopThread` stops the server, drains connections, closes IO threads, waits for the startup worker handle, closes DB/config state, logs completion, flushes logs, and posts `WM_CLOSE` only when its argument is nonzero.
- `CScreen::Add` writes colored fixed-width rows into the screen buffer and scrolls when the configured height is reached.
- `CStatus::Update` rebuilds the status screen and invalidates the main window.

## Rebuilt State

- `GuiApp::Run` now starts `Application::Start("DBConfig.txt", instance, hwnd)` from a `_beginthreadex` worker after `InitInstance`, matching the original `WinMain` control-flow position.
- `Application::Start` now follows the recovered startup gate/log order for `CIOException`, pending mail cleanup SQL, ready timestamp logging, flush, and final enable.
- `WM_CREATE` now only starts the recovered stop-check timer.
- `WM_COMMAND` `0x8009` now gates on recovered `CIOException::Disable()` and starts an async shutdown worker instead of blocking the UI thread. The worker waits for startup to finish before calling `Application::Stop()` and posts `WM_CLOSE` when the original `lParam` close flag is nonzero.
- Main-screen log output is now fed through the recovered `CLog::AddV`-style logger sink instead of manual startup/menu screen text.
- `ScreenBuffer` now protects add/clear/paint operations with a mutex so the startup worker can append screen rows while the GUI thread paints.

## Remaining Verification Gates

- Golden-compare startup, DB login, about, menu, status, shutdown prompt, and disconnect-shutdown visuals against the original EXE.
- Recover exact `CLink`/`CScreen` lock objects and verify live GUI invalidation timing against original traces.
