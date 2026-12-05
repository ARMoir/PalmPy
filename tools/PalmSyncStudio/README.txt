PALMSYNC STUDIO - preview 0.2.4

WINDOWS USB DRIVER SETUP (ONE TIME)

WinUSB is included with Windows 10/11. Use Zadig to associate the Palm's
USB HotSync interface with it if the browser cannot access the device.

Official Zadig download: https://zadig.akeo.ie/
Zadig usage: https://github.com/pbatard/libwdi/wiki/Zadig
Microsoft WinUSB documentation:
https://learn.microsoft.com/en-us/windows-hardware/drivers/usbcon/introduction-to-winusb-for-developers

1. Close legacy HotSync Manager and other USB tools.
2. Connect the Palm using a USB data/sync cable or cradle. Start HotSync
   to make its USB interface visible.
3. Run Zadig with administrator approval. Use Options > List All Devices
   if necessary.
4. Select ONLY the Palm/Sony HotSync device or its correct interface.
   The tested Sony TJ-series device appeared as Sony TJ (054C:0169).
   Other devices can have different USB IDs. Confirm in Device Manager
   if uncertain; do not change unrelated devices or USB hubs.
5. If WinUSB is already assigned, skip the change. Otherwise select
   WinUSB (not libusbK or libusb-win32) as the target and choose
   Install Driver or Replace Driver.
6. Close Zadig and start a fresh HotSync session for PalmSync Studio.

If the device vanishes, start HotSync again. Verify the driver in Device
Manager if WebUSB cannot open it. Replacing a legacy Palm USB driver may
break old HotSync software; use driver rollback if available or reinstall
the original compatible driver to restore it. Serial-only cradles are not
covered by these WebUSB instructions.

STARTING PALMSYNC STUDIO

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
A consecutive HotSync handshake timed out on version 0.1. Version 0.2 uses
one selected USB device per operation, explicit close on success/failure,
separate handshake/startup/end timeouts, and a retry button that retains
selected files. If the handshake stalls, cancel HotSync on the Palm, click
Retry last operation, and initiate a new USB HotSync. The Sony must finish
disconnecting before retrying. No automatic retries after a transfer starts.
If cleanup cannot be confirmed, close and reopen the tab. Reset connection
cancels an active connection or clears the remembered device when idle.
Version 0.2 needs real-hardware regression testing; backups remain untested.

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

Version 0.2 diagnostics report connection phases and handshake byte counts,
not raw Palm database records. No driver changes are needed after a successful
USB open and claim. Run node --test session.test.cjs for mock lifecycle tests.

Transfer watchdog: every DLP request has a 15-second response deadline.
Successful requests start a fresh deadline; a silent database operation
stops the connection, skips further commands and closes USB. A separate
30-minute total operation limit remains as a final safeguard. A timed-out
write is not retried automatically because a database may be incomplete.

Version 0.2.1 fixes browser timer receiver binding ('Illegal invocation')
when opening USB. Close the old tab, update the source, and restart Start.cmd.

Version 0.2.2 adds experimental Sony TJ (054c:0169) initial NetSync wakeup
recovery: only an exact 22-byte headerless first handshake request is
reframed. Normal frames and fragmented headers pass through unchanged.
Logs show the initial input length and six-byte prefix if recovery does not
match. The hypothesis comes from the owner's 22-byte receive / zero-byte
send timeout; real hardware verification is still required.

Version 0.2.3 follows pilot-link net_rx() headerless first-packet handling
for Sony TJ devices. The observed first input is 22 bytes starting 90 01;
recognize its length and opcode rather than requiring all fields to match a
sample capture. Preserve all original bytes. Normal frames pass unchanged.
Reference: https://github.com/jichu4n/pilot-link/blob/master/libpisock/net.c
Hardware confirmation of the recovered handshake is pending.

Version 0.2.4 uses split writes for large, valid Sony TJ NetSync frames:
6-byte header followed by body chunks of at most 4096 bytes, following
pilot-link net_tx() USB compatibility guidance. Small frames keep the
previously working path. Resource timeout diagnostics include type, ID and
size. Short USB writes are errors; cancellation stops subsequent chunks.
The owner's 0.2.2 SimCity installation completed the handshake but stalled
on a resource write. The split-write fix needs hardware validation.
