# Gives the board your Wi-Fi details over the USB cable. Close the Arduino Serial Monitor first.
#   powershell -ExecutionPolicy Bypass -File tools\set-wifi.ps1 [-Port COM21]
# The password is hidden while you type and goes only to the board.
param([string]$Port = "COM21")
$ssid = (Read-Host "Wi-Fi network name (2.4 GHz)").Trim()
$secure = Read-Host "Wi-Fi password (hidden)" -AsSecureString
$pass = [System.Net.NetworkCredential]::new("", $secure).Password
if (-not $ssid) { Write-Host "No network name given, so nothing was sent."; exit 1 }
$sp = [System.IO.Ports.SerialPort]::new($Port, 115200)
$sp.DtrEnable = $false; $sp.RtsEnable = $false; $sp.ReadTimeout = 500
$sp.Encoding = [System.Text.Encoding]::UTF8
try { $sp.Open() } catch { Write-Host "Can't open $Port. Is the board plugged in, and is the Serial Monitor closed?"; exit 1 }
$sp.Write("wifi`t$ssid`t$pass`n")
$pass = $null
Write-Host "Sent. Waiting for the board to join $ssid ..."
$until = (Get-Date).AddSeconds(45); $done = $false
while ((Get-Date) -lt $until -and -not $done) {
  try { $line = $sp.ReadLine().Trim() } catch { continue }
  if ($line -match "^(Wi-Fi|Joining|On |ERROR)") { Write-Host "  $line" }
  if ($line -match "^On .*http://") { $done = $true }
}
$sp.Close()
if ($done) { Write-Host "Done. Open that address on your phone." } else { Write-Host "It hasn't joined yet. Check the name and password, then run this again." }
