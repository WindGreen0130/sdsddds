param([int]$ListenPort = 8765, [switch]$PromptForKey)
$ErrorActionPreference = 'Stop'
$origin = "http://127.0.0.1:$ListenPort"
$pidFile = Join-Path $PSScriptRoot ".vibe32-bridge-$ListenPort.pid"
$key = $env:OPENAI_API_KEY
if ($PromptForKey) {
    $secret = Read-Host 'OpenAI API key' -AsSecureString
    $key = [Net.NetworkCredential]::new('', $secret).Password.Trim()
    if (!$key) { throw 'An OpenAI API key is required.' }
    if (Test-Path -LiteralPath $pidFile) {
        $previousId = [int](Get-Content -LiteralPath $pidFile -Raw)
        $previous = Get-CimInstance Win32_Process -Filter "ProcessId = $previousId"
        if ($previous.CommandLine -and $previous.CommandLine.Contains($PSCommandPath)) {
            Stop-Process -Id $previousId
            Wait-Process -Id $previousId -Timeout 3 -ErrorAction SilentlyContinue
        }
    }
}
Add-Type -AssemblyName System.Net.Http
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$api = [Net.Http.HttpClient]::new()
$api.Timeout = [TimeSpan]::FromSeconds(110)
$serial = New-Object System.IO.Ports.SerialPort 'COM4',115200
$serial.ReadTimeout = 2500
$serial.WriteTimeout = 2500
$listener = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback, $ListenPort)
$latin = [Text.Encoding]::GetEncoding(28591)
$utf8 = [Text.Encoding]::UTF8

function ErrorBody([string]$message) {
    return $utf8.GetBytes((@{error = @{message = $message}} | ConvertTo-Json -Compress))
}

try {
    $listener.Start()
    Set-Content -LiteralPath $pidFile -Value $PID -Encoding ascii
    Write-Output "Vibe32 USB: $origin/"
    while ($true) {
        $client = $listener.AcceptTcpClient()
        try {
            $stream = $client.GetStream()
            $stream.ReadTimeout = 3000
            $stream.WriteTimeout = 3000
            $reader = [IO.StreamReader]::new($stream, $latin, $false)
            $request = $reader.ReadLine()
            if (!$request) { continue }
            $headers = @{}
            for ($i = 0; $i -lt 64; $i++) {
                $line = $reader.ReadLine()
                if (!$line) { break }
                if ($line -match '^([^:]+):\s*(.*)$') { $headers[$Matches[1]] = $Matches[2] }
            }
            $type = 'application/json'
            $status = '404 Not Found'
            $body = [byte[]]::new(0)
            if ($request -match '^GET / HTTP/1\.[01]$') {
                $type = 'text/html; charset=utf-8'
                try {
                    $serial.Open()
                    try {
                        $serial.DiscardInBuffer()
                        $serial.Write('!')
                        do { $frame = $serial.ReadLine() } until ($frame -match '^VIBE32 ([0-9]{1,6})\r?$')
                        $size = [int]$Matches[1]
                        $body = [byte[]]::new($size)
                        for ($offset = 0; $offset -lt $size;) {
                            $offset += $serial.Read($body, $offset, $size - $offset)
                        }
                        $status = '200 OK'
                    } finally { $serial.Close() }
                } catch {
                    $status = '503 Service Unavailable'
                    $body = $utf8.GetBytes('Vibe32 is unavailable on COM4. Check USB and close any serial monitor.')
                }
            } elseif ($request -match '^POST /api/(chat|key) HTTP/1\.[01]$') {
                $route = $Matches[1]
                $payload = $null
                $size = 0
                if ($headers.Origin -cne $origin -or $headers.Host -cne "127.0.0.1:$ListenPort" -or $headers.'Content-Type' -notmatch '^application/json(?:\s*;|$)') {
                    $status = '403 Forbidden'
                    $body = ErrorBody 'Use the Vibe32 USB page to send requests.'
                } elseif (![int]::TryParse($headers.'Content-Length', [ref]$size) -or $size -lt 1 -or $size -gt 1048576) {
                    $status = '413 Content Too Large'
                    $body = ErrorBody 'Conversation request is too large.'
                } else {
                    $buffer = [char[]]::new($size)
                    if ($reader.ReadBlock($buffer, 0, $size) -ne $size) { continue }
                    $payload = $latin.GetBytes($buffer)
                }
                if ($payload -and $route -eq 'key') {
                    try {
                        $candidate = ($utf8.GetString($payload) | ConvertFrom-Json).key
                        if ($candidate -isnot [string] -or $candidate -notmatch '^sk-[A-Za-z0-9_-]{4,500}$') { throw 'Invalid key format' }
                        $key = $candidate
                        $status = '204 No Content'
                    } catch {
                        $status = '400 Bad Request'
                        $body = ErrorBody 'Enter a valid OpenAI API key.'
                    }
                } elseif ($payload -and !$key) {
                    $status = '503 Service Unavailable'
                    $body = $utf8.GetBytes('{"error":{"code":"missing_key","message":"Enter your OpenAI API key in AI settings."}}')
                } elseif ($payload) {
                    $upstream = [Net.Http.HttpRequestMessage]::new('POST', 'https://api.openai.com/v1/chat/completions')
                    try {
                        $upstream.Headers.Authorization = [Net.Http.Headers.AuthenticationHeaderValue]::new('Bearer', $key)
                        $upstream.Content = [Net.Http.ByteArrayContent]::new($payload)
                        $upstream.Content.Headers.ContentType = [Net.Http.Headers.MediaTypeHeaderValue]::new('application/json')
                        $reply = $api.SendAsync($upstream).GetAwaiter().GetResult()
                        try {
                            $status = "$([int]$reply.StatusCode) OpenAI"
                            $body = $reply.Content.ReadAsByteArrayAsync().GetAwaiter().GetResult()
                        } finally { $reply.Dispose() }
                    } catch {
                        $status = '502 Bad Gateway'
                        $body = ErrorBody 'Could not reach OpenAI. Check the computer internet connection.'
                    } finally { $upstream.Dispose() }
                }
         }
            $header = [Text.Encoding]::ASCII.GetBytes("HTTP/1.1 $status`r`nContent-Type: $type`r`nContent-Length: $($body.Length)`r`nCache-Control: no-store`r`nConnection: close`r`n`r`n")
            $stream.Write($header, 0, $header.Length)
            $stream.Write([byte[]]$body, 0, $body.Length)
        } catch {
            Write-Warning $_.Exception.Message
        } finally { $client.Dispose() }
    }
} finally {
    $listener.Stop()
    $serial.Dispose()
    $api.Dispose()
}