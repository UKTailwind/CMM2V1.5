& {
$ip = '192.168.1.50'      # <-- put your printer's address here

# Asks the printer what it can do (AirPrint / IPP). It prints nothing and changes nothing.
$want = 'printer-make-and-model ipp-versions-supported uri-security-supported printer-uri-supported operations-supported ' +
  'document-format-supported urf-supported pwg-raster-document-type-supported pwg-raster-document-resolution-supported ' +
  'pwg-raster-document-sheet-back jpeg-features-supported compression-supported printer-resolution-supported ' +
  'print-color-mode-supported print-quality-supported print-scaling-supported sides-supported media-default media-ready ' +
  'media-supported media-type-supported media-top-margin-supported media-bottom-margin-supported media-left-margin-supported ' +
  'media-right-margin-supported job-creation-attributes-supported printer-state printer-state-reasons' -split ' '

function Ask($path, $tls, $ver) {
  $r = @{ http = ''; ipp = -1; body = $null }
  $m = New-Object IO.MemoryStream
  $put = { param([byte[]]$b) $m.Write($b, 0, $b.Length) }
  $att = { param($tag, $name, $val) $n = [Text.Encoding]::UTF8.GetBytes($name); $v = [Text.Encoding]::UTF8.GetBytes($val)
    & $put (@($tag, 0, $n.Length) + $n + @(0, $v.Length) + $v) }
  & $put @($ver, $(if ($ver -eq 1) { 1 } else { 0 }), 0, 0x0B, 0, 0, 0, 1, 1)
  & $att 0x47 'attributes-charset' 'utf-8'
  & $att 0x48 'attributes-natural-language' 'en'
  & $att 0x45 'printer-uri' "ipp://$ip$path"
  $first = 'requested-attributes'; foreach ($a in $want) { & $att 0x44 $first $a; $first = '' }
  & $put @(3)
  $req = $m.ToArray(); $c = New-Object Net.Sockets.TcpClient
  try {
    if (-not $c.ConnectAsync($ip, 631).Wait(5000)) { $r.http = 'no answer'; return $r }
    $s = $c.GetStream(); $s.ReadTimeout = 10000
    if ($tls) { $s = New-Object Net.Security.SslStream($s, $false, { $true }); $s.AuthenticateAsClient($ip, $null, [Security.Authentication.SslProtocols]::Tls12, $false) }
    $h = [Text.Encoding]::ASCII.GetBytes("POST $path HTTP/1.1`r`nHost: ${ip}:631`r`nContent-Type: application/ipp`r`nContent-Length: $($req.Length)`r`nConnection: close`r`n`r`n")
    $s.Write($h, 0, $h.Length); $s.Write($req, 0, $req.Length); $s.Flush()
    $in = New-Object IO.MemoryStream; $buf = New-Object byte[] 8192
    try { while (($n = $s.Read($buf, 0, 8192)) -gt 0) { $in.Write($buf, 0, $n)
        $t = [Text.Encoding]::GetEncoding(28591).GetString($in.ToArray()); $e = $t.IndexOf("`r`n`r`n")
        if ($e -gt 0 -and $t -match '(?i)\r\nContent-Length: *(\d+)' -and $t.Length -ge $e + 4 + [int]$Matches[1]) { break }
        if ($e -gt 0 -and $t -match '(?i)\r\nTransfer-Encoding: *chunked' -and $t.EndsWith("`r`n0`r`n`r`n")) { break } } } catch { }
    $t = [Text.Encoding]::GetEncoding(28591).GetString($in.ToArray())
    if ($t -match '^HTTP/1\.\d 100') { $t = $t.Substring($t.IndexOf("`r`n`r`n") + 4) }
    if ($t -notmatch '^HTTP/1\.\d (\d+)') { $r.http = 'closed without a reply'; return $r }
    $r.http = $Matches[1]; $e = $t.IndexOf("`r`n`r`n"); $b = $t.Substring($e + 4)
    if ($t.Substring(0, $e) -match '(?i)\r\nTransfer-Encoding: *chunked') { $o = ''; while ($b -match '^([0-9A-Fa-f]+)[^\r]*\r\n') { $k = [Convert]::ToInt32($Matches[1], 16); if ($k -eq 0) { break }; $o += $b.Substring($Matches[0].Length, $k); $b = $b.Substring($Matches[0].Length + $k + 2) }; $b = $o }
    $r.body = [Text.Encoding]::GetEncoding(28591).GetBytes($b); if ($r.body.Length -ge 8) { $r.ipp = $r.body[2] * 256 + $r.body[3] }
  } catch { $x = $_.Exception; while ($x.InnerException) { $x = $x.InnerException }; $r.http = 'failed: ' + ($x.Message -replace '\s+', ' ' -replace [regex]::Escape($ip), 'printer') } finally { $c.Close() }
  $r }

function Show($b) {
  $i = 8; $deep = 0; $name = ''; $all = [ordered]@{}; $int = { param($p) ([int]$b[$p] -shl 24) -bor ([int]$b[$p + 1] -shl 16) -bor ([int]$b[$p + 2] -shl 8) -bor [int]$b[$p + 3] }
  while ($i -lt $b.Length -and $b[$i] -ne 3) {
    $tag = $b[$i]; $i++; if ($tag -lt 16) { continue }
    $n = $b[$i] * 256 + $b[$i + 1]; $nm = [Text.Encoding]::UTF8.GetString($b, $i + 2, $n); $i += 2 + $n; $n = $b[$i] * 256 + $b[$i + 1]; $p = $i + 2; $i = $p + $n
    if ($tag -eq 0x34) { $deep++; continue }; if ($tag -eq 0x37) { $deep--; continue }; if ($deep) { continue }
    if ($nm) { $name = $nm }; if ($want -notcontains $name) { continue }
    $v = switch ($tag) { 0x21 { & $int $p } 0x23 { & $int $p } 0x22 { [bool]$b[$p] } 0x33 { "$(& $int $p)-$(& $int ($p + 4))" }
      0x32 { "$(& $int $p)x$(& $int ($p + 4))$(if ($b[$p + 8] -eq 3) { 'dpi' } else { 'dpcm' })" } default { [Text.Encoding]::UTF8.GetString($b, $p, $n) } }
    if ($name -eq 'printer-uri-supported') { $v = $v -replace '//[^/:]+', '//printer' }
    if ($name -eq 'media-supported' -and $v -notmatch 'iso_a4_|na_letter_') { continue }
    if (-not $all.Contains($name)) { $all[$name] = @() }; $all[$name] += $v }
  foreach ($k in $all.Keys) { "${k}: $($all[$k] -join ', ')" } }

$out = & {
  'Printer check 1'; $ok = $null; $path = '/ipp/print'
  foreach ($p in '/ipp/print', '/ipp/printer', '/ipp', '/') {
    foreach ($v in 2, 1) { $a = Ask $p $false $v; "plain, $p, IPP ${v}.x: $($a.http)$(if ($a.ipp -ge 0) { ', status 0x{0:x4}' -f $a.ipp })"
      if ($a.ipp -ge 0 -and $a.ipp -lt 256) { $ok = $a; $path = $p; break }; if ($a.ipp -ne 0x0503) { break } }
    if ($ok -or $a.http -notmatch '^(400|403|404|405|200)$') { break } }
  foreach ($v in 2, 1) { $a = Ask $path $true $v; "encrypted, $path, IPP ${v}.x: $($a.http)$(if ($a.ipp -ge 0) { ', status 0x{0:x4}' -f $a.ipp })"; if ($a.ipp -ne 0x0503) { break } }
  if (-not $ok -and $a.ipp -ge 0 -and $a.ipp -lt 256) { $ok = $a }
  if ($ok) { Show $ok.body } else { 'The printer gave no details.' } }
$out; try { $out | Set-Clipboard; "`n(This is on the clipboard: paste it into your reply.)" } catch { }
}
