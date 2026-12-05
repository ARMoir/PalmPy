PALMSYNC STUDIO - preview 0.1

1. Extract the ZIP to a normal folder (do not launch from inside the ZIP).
2. Close old browser HotSync demos, Node HotSync sessions, and usbipd attach.
3. Double-click Start.cmd. It uses the existing Node.js and palm-sync source
   you installed under %USERPROFILE%\PalmSync\palm-sync-master. It builds a
   browser-only engine on first launch; no npm install or native USB module
   is needed at runtime. Keep its console window open.
4. Edge opens at http://127.0.0.1:8765/. Chrome also works.
5. Choose PalmPy.prc (already in your PalmSync folder), then start HotSync on
   the Palm, click Install on Palm, and choose the Palm in the USB picker.
   If the Palm times out, initiate HotSync again while the page is waiting.

The browser uses the same WebUSB transport as the original palm-sync demo.
It bypasses the Node libusb path that failed on the Sony. WinUSB is still
required; if you switched to libusbK, the browser may require switching back.
Real hardware validation (2026-12-05): Sony CLIE PEG-TJ37, Windows 11,
WinUSB and browser WebUSB: enumerated 62 internal databases and installed
PalmPy.prc successfully in about three seconds. PalmPy then launched.
A consecutive HotSync handshake timed out; reset the connection or close
and reopen the page between sessions. Backups are not yet hardware-tested.

List device reads the internal RAM database inventory. Select one or more
entries, start a fresh HotSync, and Back up selected. A ZIP download link
appears after reading. The archive may contain private data: store it safely.
No cloud calls are made by the app; the local server serves static files only.
Replace existing databases is OFF by default. Enabling it deletes an existing
copy before writing, so a failed transfer can leave a partial database.
No full two-way contacts/calendar synchronization or SD card management.

If your palm-sync source is somewhere else, set PALM_SYNC_SOURCE to its folder
before launching Start.cmd. Delete engine.js to rebuild it from that source.
The engine is built locally from your installed upstream source; this ZIP
contains only the new frontend, launcher, and local server, not upstream code.
Upstream: https://github.com/jichu4n/palm-sync (Apache-2.0).

Validation: JavaScript syntax and binary/ZIP format checks performed.
Windows launch, browser bundle generation, device listing and PRC transfer
confirmed on the Sony TJ37 by the owner. Other devices remain untested.
