$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (!(Test-Path 'vendor/glfw/src/init.c')) {
    & python prepare_deps.py
    if ($LASTEXITCODE -ne 0) { throw 'Dependency extraction failed' }
}
New-Item -ItemType Directory -Force build | Out-Null
$sources = @('context','init','input','monitor','platform','vulkan','window',
    'egl_context','osmesa_context','null_init','null_monitor','null_window',
    'null_joystick','win32_init','win32_joystick','win32_monitor','win32_window',
    'wgl_context','win32_module','win32_time','win32_thread')
Push-Location build
try {
    foreach ($source in $sources) {
        & gcc -O2 -D_GLFW_WIN32 -I../vendor/glfw/include -c "../vendor/glfw/src/$source.c" -o "$source.o"
        if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $source" }
    }
    & gcc -O2 -I../vendor/glad/include -c ../vendor/glad/src/glad.c -o glad.o
    if ($LASTEXITCODE -ne 0) { throw 'GLAD compilation failed' }
    $objects = @(Get-ChildItem -Filter '*.o' | ForEach-Object { $_.Name })
    & g++ -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -I../vendor/glad/include -I../vendor/glfw/include -I../vendor/glm '-I../头文件' ../main.cpp @objects -o QuietThreshold.exe -lopengl32 -lgdi32 -luser32 -lshell32
    if ($LASTEXITCODE -ne 0) { throw 'Link failed' }
    Copy-Item ../shaders -Destination . -Recurse -Force
} finally { Pop-Location }
Write-Host 'Built build/QuietThreshold.exe'
