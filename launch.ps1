$ErrorActionPreference = "Stop"

Write-Host "Compiling ReLoop C Backend..." -ForegroundColor Cyan
if (Get-Command gcc -ErrorAction SilentlyContinue) {
    gcc backend/server.c -O2 -Wall -Wextra -o reloop_server.exe -lws2_32
} elseif (Get-Command clang -ErrorAction SilentlyContinue) {
    clang backend/server.c -O2 -Wall -Wextra -o reloop_server.exe -lws2_32
} else {
    Write-Error "No C compiler (gcc or clang) found in PATH. Install MinGW-w64 or LLVM."
    exit 1
}

Write-Host "Starting ReLoop server at http://localhost:8080 ..." -ForegroundColor Green
Start-Process "http://localhost:8080"
.\reloop_server.exe
